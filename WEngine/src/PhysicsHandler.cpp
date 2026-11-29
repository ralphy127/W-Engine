#include <WEngine/PhysicsHandler.h>

#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace w_engine {

namespace {

constexpr int kOverlapResolveIterations = 4;
constexpr int kSweepIterations = 3;
constexpr double kFaceEps = 1e-5;
constexpr double kTieEps = 1e-7;
constexpr float kWallProbeMargin = 2.5f;
constexpr float kMaxRayStep = 4.0f;
constexpr float kRayStepTileFactor = 0.25f;

struct TileRange {
    int32_t min{};
    int32_t max{};
};

struct OverlapPush {
    bool found{false};
    bool unblocked{false};
    double pen{std::numeric_limits<double>::infinity()};
    int normalX{0};
    int normalY{0};
    float target{0.f};
};

struct SweepState {
    double curX{};
    double curY{};
    double w{};
    double h{};
    double remX{};
    double remY{};
    double tileSizeD{};
};

struct SweepHit {
    bool found{false};
    double t{2.0};
    int normalX{0};
    int normalY{0};
    double hitEdge{0.0};
    bool isCornerTie{true};
};

/// @brief Tile ID -1 is air and 1 is a non-solid spike hazard; all others are solid walls.
constexpr bool isSolidTile(int tileId) noexcept {
    return tileId != -1 && tileId != 1;
}

bool isSolidTileAt(const TileLayer::Grid& map, int32_t tileX, int32_t tileY) {
    if (tileY < 0 || tileY >= static_cast<int32_t>(map.size())) {
        return false;
    }
    if (tileX < 0 || tileX >= static_cast<int32_t>(map[tileY].size())) {
        return false;
    }
    return isSolidTile(map[tileY][tileX]);
}

TileRange computeTileRange(
    double minCoord,
    double maxCoord,
    double tileSize,
    int32_t count) {

    const auto minTile = static_cast<int32_t>(std::floor(minCoord / tileSize));
    const auto maxTile = static_cast<int32_t>(std::ceil(maxCoord / tileSize)) - 1;
    return {
        std::max<int32_t>(0, minTile),
        std::min<int32_t>(count - 1, maxTile)
    };
}

/// @brief Computes `edge - size` as float while guaranteeing `(double)res + (double)size <= edge`.
float snapMaxEdge(float edge, float size) {
    float snapped = edge - size;
    while (static_cast<double>(snapped) + static_cast<double>(size) > static_cast<double>(edge)) {
        snapped = std::nextafter(snapped, -std::numeric_limits<float>::infinity());
    }
    return snapped;
}

void resolveSingleAttack(DynamicEntity& attacker, DynamicEntity& target) {
    if (!attacker.isAttacking()) {
        return;
    }
    const auto weaponHitbox = attacker.getWeaponHitbox();
    if (!weaponHitbox.has_value()) {
        return;
    }
    const auto targetHitbox = target.getHitbox();
    if (!SDL_HasIntersectionF(&weaponHitbox.value(), &targetHitbox) ||
        !attacker.registerHit(target.getId())) {
        return;
    }

    const auto& attackData = attacker.getCurrentAttackDataView();
    target.dealDamage(attackData.damage);
    if (attackData.onHit) {
        attackData.onHit();
    }
}

void considerOverlapPush(
    OverlapPush& best,
    double pen,
    bool blocked,
    int nx,
    int ny,
    float targetCoord) {

    if (pen <= 0.0) {
        return;
    }
    const bool unblocked = !blocked;
    const bool better =
        (!best.found) ||
        (unblocked && !best.unblocked) ||
        (unblocked == best.unblocked && pen < best.pen);
    if (!better) {
        return;
    }
    best = {true, unblocked, pen, nx, ny, targetCoord};
}

void evaluateTileOverlap(
    const TileLayer::Grid& map,
    const SDL_FRect& hitbox,
    int32_t tileX,
    int32_t tileY,
    float tileSizeF,
    OverlapPush& best) {

    const double boxLeft = static_cast<double>(hitbox.x);
    const double boxRight = boxLeft + static_cast<double>(hitbox.w);
    const double boxTop = static_cast<double>(hitbox.y);
    const double boxBottom = boxTop + static_cast<double>(hitbox.h);

    const float tileLeftF = static_cast<float>(tileX) * tileSizeF;
    const float tileRightF = tileLeftF + tileSizeF;
    const float tileTopF = static_cast<float>(tileY) * tileSizeF;
    const float tileBottomF = tileTopF + tileSizeF;

    const double tileLeft = static_cast<double>(tileLeftF);
    const double tileRight = static_cast<double>(tileRightF);
    const double tileTop = static_cast<double>(tileTopF);
    const double tileBottom = static_cast<double>(tileBottomF);

    if (boxLeft >= tileRight || boxRight <= tileLeft ||
        boxTop >= tileBottom || boxBottom <= tileTop) {
        return;
    }

    considerOverlapPush(
        best,
        boxRight - tileLeft,
        isSolidTileAt(map, tileX - 1, tileY),
        -1,
        0,
        snapMaxEdge(tileLeftF, hitbox.w));
    considerOverlapPush(
        best,
        tileRight - boxLeft,
        isSolidTileAt(map, tileX + 1, tileY),
        1,
        0,
        tileRightF);
    considerOverlapPush(
        best,
        boxBottom - tileTop,
        isSolidTileAt(map, tileX, tileY - 1),
        0,
        -1,
        snapMaxEdge(tileTopF, hitbox.h));
    considerOverlapPush(
        best,
        tileBottom - boxTop,
        isSolidTileAt(map, tileX, tileY + 1),
        0,
        1,
        tileBottomF);
}

OverlapPush findBestOverlapPush(
    const TileLayer::Grid& map,
    const SDL_FRect& hitbox,
    uint32_t tileSize) {

    const double tileSizeD = static_cast<double>(tileSize);
    const float tileSizeF = static_cast<float>(tileSize);
    const double boxLeft = static_cast<double>(hitbox.x);
    const double boxRight = boxLeft + static_cast<double>(hitbox.w);
    const double boxTop = static_cast<double>(hitbox.y);
    const double boxBottom = boxTop + static_cast<double>(hitbox.h);

    const auto rows = computeTileRange(
        boxTop, boxBottom, tileSizeD, static_cast<int32_t>(map.size()));
    OverlapPush best{};

    for (int32_t tileY = rows.min; tileY <= rows.max; ++tileY) {
        const auto mapWidth = static_cast<int32_t>(map[tileY].size());
        if (mapWidth <= 0) {
            continue;
        }
        const auto cols = computeTileRange(boxLeft, boxRight, tileSizeD, mapWidth);
        for (int32_t tileX = cols.min; tileX <= cols.max; ++tileX) {
            if (isSolidTile(map[tileY][tileX])) {
                evaluateTileOverlap(map, hitbox, tileX, tileY, tileSizeF, best);
            }
        }
    }
    return best;
}

void applyOverlapPush(
    const OverlapPush& push,
    SDL_FRect& hitbox,
    utils::f2v& velocity,
    bool& landed) {

    if (push.normalX != 0) {
        hitbox.x = push.target;
        if ((push.normalX < 0 && velocity.x > 0.f) ||
            (push.normalX > 0 && velocity.x < 0.f)) {
            velocity.x = 0.f;
        }
        return;
    }

    hitbox.y = push.target;
    if (push.normalY < 0 && velocity.y >= 0.f) {
        velocity.y = 0.f;
        landed = true;
    } else if (push.normalY > 0 && velocity.y < 0.f) {
        velocity.y = 0.f;
    }
}

bool computeAxisSlab(
    double cur,
    double rem,
    double minBound,
    double maxBound,
    double& outEntry,
    double& outExit) {

    if (rem == 0.0) {
        if (cur <= minBound || cur >= maxBound) {
            return false;
        }
        outEntry = -std::numeric_limits<double>::infinity();
        outExit = std::numeric_limits<double>::infinity();
        return true;
    }
    if (rem > 0.0) {
        const double distEntry = minBound - cur;
        outEntry = (distEntry < 0.0 && distEntry >= -kFaceEps) ? 0.0 : (distEntry / rem);
        outExit = (maxBound - cur) / rem;
        return true;
    }
    const double distEntry = maxBound - cur;
    outEntry = (distEntry > 0.0 && distEntry <= kFaceEps) ? 0.0 : (distEntry / rem);
    outExit = (minBound - cur) / rem;
    return true;
}

bool resolveTileHitAxes(
    const TileLayer::Grid& map,
    int32_t tileX,
    int32_t tileY,
    double tileLeft,
    double tileTop,
    const SweepState& s,
    double txEntry,
    double tyEntry,
    SweepHit& outHit) {

    const double tileRight = tileLeft + s.tileSizeD;
    const double tileBottom = tileTop + s.tileSizeD;
    const bool xFaceInternal = (s.remX == 0.0) ||
        (s.remX > 0.0 ? isSolidTileAt(map, tileX - 1, tileY)
                      : isSolidTileAt(map, tileX + 1, tileY));
    const bool yFaceInternal = (s.remY == 0.0) ||
        (s.remY > 0.0 ? isSolidTileAt(map, tileX, tileY - 1)
                      : isSolidTileAt(map, tileX, tileY + 1));

    if (txEntry > tyEntry + kTieEps) {
        if (xFaceInternal) {
            return false;
        }
        outHit.normalX = (s.remX > 0.0) ? -1 : 1;
        outHit.hitEdge = (s.remX > 0.0) ? tileLeft : tileRight;
        return true;
    }
    if (tyEntry > txEntry + kTieEps) {
        if (yFaceInternal) {
            return false;
        }
        outHit.normalY = (s.remY > 0.0) ? -1 : 1;
        outHit.hitEdge = (s.remY > 0.0) ? tileTop : tileBottom;
        return true;
    }

    // Exact (or near-exact) corner hit between X and Y slabs
    if (xFaceInternal && yFaceInternal) {
        return false;
    }
    outHit.isCornerTie = (!xFaceInternal && !yFaceInternal);
    if (xFaceInternal || (!yFaceInternal && s.remY > 0.0)) {
        // Favor landing cleanly on top of exposed top corner ledges
        outHit.normalY = (s.remY > 0.0) ? -1 : 1;
        outHit.hitEdge = (s.remY > 0.0) ? tileTop : tileBottom;
    } else {
        // Favor sliding cleanly along side walls on exposed bottom corner vertices
        outHit.normalX = (s.remX > 0.0) ? -1 : 1;
        outHit.hitEdge = (s.remX > 0.0) ? tileLeft : tileRight;
    }
    return true;
}

void testTileSweep(
    const TileLayer::Grid& map,
    int32_t tileX,
    int32_t tileY,
    const SweepState& s,
    SweepHit& best) {

    const double tileLeft = static_cast<double>(tileX) * s.tileSizeD;
    const double tileTop = static_cast<double>(tileY) * s.tileSizeD;

    double txEntry = 0.0;
    double txExit = 0.0;
    if (!computeAxisSlab(s.curX, s.remX, tileLeft - s.w, tileLeft + s.tileSizeD, txEntry, txExit)) {
        return;
    }

    double tyEntry = 0.0;
    double tyExit = 0.0;
    if (!computeAxisSlab(s.curY, s.remY, tileTop - s.h, tileTop + s.tileSizeD, tyEntry, tyExit)) {
        return;
    }

    const double tEntry = std::max(txEntry, tyEntry);
    const double tExit = std::min(txExit, tyExit);
    if (tEntry < 0.0 || tEntry >= 1.0 || tEntry >= tExit) {
        return;
    }

    SweepHit candidate{};
    candidate.found = true;
    candidate.t = tEntry;
    candidate.isCornerTie = false;
    if (!resolveTileHitAxes(map, tileX, tileY, tileLeft, tileTop, s, txEntry, tyEntry, candidate)) {
        return;
    }

    const bool isEarlier =
        (!best.found) ||
        (tEntry < best.t - kTieEps) ||
        (std::abs(tEntry - best.t) <= kTieEps && !candidate.isCornerTie && best.isCornerTie);
    if (isEarlier) {
        best = candidate;
    }
}

SweepHit findEarliestSweepHit(const TileLayer::Grid& map, const SweepState& s) {
    const double broadMinX = std::min(s.curX, s.curX + s.remX);
    const double broadMaxX = std::max(s.curX, s.curX + s.remX) + s.w;
    const double broadMinY = std::min(s.curY, s.curY + s.remY);
    const double broadMaxY = std::max(s.curY, s.curY + s.remY) + s.h;

    const auto rows = computeTileRange(
        broadMinY, broadMaxY, s.tileSizeD, static_cast<int32_t>(map.size()));
    SweepHit best{};

    for (int32_t tileY = rows.min; tileY <= rows.max; ++tileY) {
        const auto mapWidth = static_cast<int32_t>(map[tileY].size());
        if (mapWidth <= 0) {
            continue;
        }
        const auto cols = computeTileRange(broadMinX, broadMaxX, s.tileSizeD, mapWidth);
        for (int32_t tileX = cols.min; tileX <= cols.max; ++tileX) {
            if (isSolidTile(map[tileY][tileX])) {
                testTileSweep(map, tileX, tileY, s, best);
            }
        }
    }
    return best;
}

void applySweepHit(
    const SweepHit& hit,
    const SDL_FRect& startHitbox,
    float targetX,
    float targetY,
    SweepState& s,
    utils::f2v& velocity,
    bool& collidedX,
    bool& collidedY,
    bool& landed) {

    if (hit.normalX != 0) {
        s.curX = (hit.normalX < 0)
            ? static_cast<double>(snapMaxEdge(static_cast<float>(hit.hitEdge), startHitbox.w))
            : static_cast<double>(static_cast<float>(hit.hitEdge));
        s.curY += hit.t * s.remY;
        s.remX = 0.0;
        s.remY = static_cast<double>(targetY) - s.curY;
        if ((velocity.y > 0.f && s.remY < 0.0) || (velocity.y < 0.f && s.remY > 0.0)) {
            s.remY = 0.0;
        }
        velocity.x = 0.f;
        collidedX = true;
        return;
    }

    s.curX += hit.t * s.remX;
    s.curY = (hit.normalY < 0)
        ? static_cast<double>(snapMaxEdge(static_cast<float>(hit.hitEdge), startHitbox.h))
        : static_cast<double>(static_cast<float>(hit.hitEdge));
    s.remY = 0.0;
    s.remX = static_cast<double>(targetX) - s.curX;
    if ((velocity.x > 0.f && s.remX < 0.0) || (velocity.x < 0.f && s.remX > 0.0)) {
        s.remX = 0.0;
    }
    if (hit.normalY < 0) {
        landed = true;
    }
    velocity.y = 0.f;
    collidedY = true;
}

} // namespace

PhysicsHandler::PhysicsHandler(Settings& settings) 
    : _settings(settings),
      _tileSize(settings.getTileSize()) {
    
    _settings.registerObserver(*this);

    SDL_LogDebug(utils::LOG_CATEGORY_SETUP, "Physics handler created");
}

PhysicsHandler::~PhysicsHandler() { 
    _settings.unregisterObserver(*this);

    SDL_LogDebug(utils::LOG_CATEGORY_CLEANUP, "Physics handler destroyed"); 
}

void PhysicsHandler::applyGravity(DynamicEntity& entity, float deltaTime) const {
    if (!entity.isGravityEnabled())
        return;

    auto vel = entity.getVel();
    const auto deltaVy = _gAcceleration * deltaTime;

    if (!entity.isOnGround()) {
        vel.y += (vel.y < 0.f) ? deltaVy : (_fallGMultiplier * deltaVy);
        vel.y = std::min(vel.y, entity.getMaxFallSpeed());
    } else if (vel.y > 0.f) {
        vel.y = 0.f;
    }

    entity.setVel(vel);
}

void PhysicsHandler::handleMapCollisions(
    DynamicEntity& entity,
    const TileLayer::Grid& map,
    float deltaTime) const 
{
    if (_tileSize == 0 || map.empty())
        return;

    auto velocity = entity.getVel();
    auto hitbox = entity.getHitbox();
    auto landed = false;

    resolveInitialOverlaps(map, hitbox, velocity, landed);

    const utils::f2v startPos{hitbox.x, hitbox.y};
    utils::f2v finalPos = startPos;
    auto collidedX = false;
    auto collidedY = false;

    if (deltaTime > 0.f) {
        sweepMapCollisions(
            map, deltaTime, hitbox, velocity, finalPos, collidedX, collidedY, landed);
    }

    // Position is set so that the subsequent DynamicEntity::applyMovement(deltaTime)
    // lands exactly on finalPos (colliding axes have velocity zeroed and are snapped directly).
    entity.setPos({
        collidedX ? finalPos.x : startPos.x,
        collidedY ? finalPos.y : startPos.y
    });

    const SDL_FRect finalHitbox{finalPos.x, finalPos.y, hitbox.w, hitbox.h};
    if (landed) {
        entity.setOnGround(true);
    }
    checkIfStillOnGround(entity, map, finalHitbox, velocity);

    checkWallContacts(entity, map, finalHitbox);
    entity.setVel(velocity);
}

bool PhysicsHandler::AABBcast(
    const SDL_Rect& source,
    const SDL_Rect& target,
    const utils::f2v& vel,
    collisionHit& outhit,
    float deltaTime) const {

    if (std::abs(vel.length()) <= std::numeric_limits<float>::epsilon())
        return false;

    auto collisionX = false;
    auto collisionY = false;

    if (std::abs(vel.x) > std::numeric_limits<float>::epsilon()) {
        auto futureX = source;
        futureX.x += static_cast<int32_t>(std::round(vel.x * deltaTime));

        if (SDL_HasIntersection(&futureX, &target)) {
            collisionX = true;
            outhit.normal.x = (vel.x > 0.f) ? -1.0f : 1.0f;
        }
    }

    if (std::abs(vel.y) > std::numeric_limits<float>::epsilon()) {
        auto futureY = source;
        futureY.y += static_cast<int32_t>(std::round(vel.y * deltaTime));

        if (SDL_HasIntersection(&futureY, &target)) {
            collisionY = true;
            outhit.normal.y = (vel.y > 0) ? -1.0f : 1.0f;
        }
    }

    return collisionX || collisionY;
}

void PhysicsHandler::handleAttacksCollisions(
    DynamicEntity& player,
    DynamicEntity& entity) const {

    if (&player == &entity) {
        throw std::runtime_error("passed two same references (player and entity)");
    }
    resolveSingleAttack(player, entity);
    resolveSingleAttack(entity, player);
}

void PhysicsHandler::resolveInitialOverlaps(
    const TileLayer::Grid& map,
    SDL_FRect& hitbox,
    utils::f2v& velocity,
    bool& landed) const {

    for (int iter = 0; iter < kOverlapResolveIterations; ++iter) {
        const auto best = findBestOverlapPush(map, hitbox, _tileSize);
        if (!best.found) {
            break;
        }
        applyOverlapPush(best, hitbox, velocity, landed);
    }
}

void PhysicsHandler::sweepMapCollisions(
    const TileLayer::Grid& map,
    float deltaTime,
    const SDL_FRect& startHitbox,
    utils::f2v& velocity,
    utils::f2v& outFinalPos,
    bool& collidedX,
    bool& collidedY,
    bool& landed) const {

    collidedX = false;
    collidedY = false;

    const float targetX = startHitbox.x + velocity.x * deltaTime;
    const float targetY = startHitbox.y + velocity.y * deltaTime;

    SweepState s{
        static_cast<double>(startHitbox.x),
        static_cast<double>(startHitbox.y),
        static_cast<double>(startHitbox.w),
        static_cast<double>(startHitbox.h),
        static_cast<double>(targetX) - static_cast<double>(startHitbox.x),
        static_cast<double>(targetY) - static_cast<double>(startHitbox.y),
        static_cast<double>(_tileSize)
    };

    for (int iter = 0; iter < kSweepIterations; ++iter) {
        if (s.remX == 0.0 && s.remY == 0.0) {
            break;
        }
        const auto hit = findEarliestSweepHit(map, s);
        if (!hit.found) {
            s.curX += s.remX;
            s.curY += s.remY;
            break;
        }
        applySweepHit(
            hit, startHitbox, targetX, targetY, s, velocity, collidedX, collidedY, landed);
    }

    outFinalPos = {
        collidedX ? static_cast<float>(s.curX) : targetX,
        collidedY ? static_cast<float>(s.curY) : targetY
    };
}

void PhysicsHandler::checkIfStillOnGround(
    DynamicEntity& entity,
    const TileLayer::Grid& map,
    const SDL_FRect& finalHitbox,
    const utils::f2v& velocity) const {

    if (velocity.y < 0.f) {
        entity.setOnGround(false);
        return;
    }

    const double tileSizeD = static_cast<double>(_tileSize);
    const double footProbeY =
        static_cast<double>(finalHitbox.y) + static_cast<double>(finalHitbox.h) + 1.0;
    const auto tileYBelow = static_cast<int32_t>(std::floor(footProbeY / tileSizeD));
    const auto mapHeight = static_cast<int32_t>(map.size());

    if (tileYBelow < 0 || tileYBelow >= mapHeight || map[tileYBelow].empty()) {
        entity.setOnGround(false);
        return;
    }

    const double leftX = static_cast<double>(finalHitbox.x);
    const double rightX = leftX + static_cast<double>(finalHitbox.w);
    const auto cols = computeTileRange(
        leftX, rightX, tileSizeD, static_cast<int32_t>(map[tileYBelow].size()));

    for (int32_t tileX = cols.min; tileX <= cols.max; ++tileX) {
        if (isSolidTile(map[tileYBelow][tileX])) {
            return;
        }
    }

    entity.setOnGround(false);
}

void PhysicsHandler::checkWallContacts(
    DynamicEntity& entity,
    const TileLayer::Grid& map,
    const SDL_FRect& finalHitbox) const {

    const auto leftX = finalHitbox.x - kWallProbeMargin;
    const auto rightX = finalHitbox.x + finalHitbox.w + kWallProbeMargin;

    const std::array<float, 3> sampleYs{
        finalHitbox.y + finalHitbox.h * 0.22f,
        finalHitbox.y + finalHitbox.h * 0.50f,
        finalHitbox.y + finalHitbox.h * 0.78f
    };

    auto leftHits = 0;
    auto rightHits = 0;
    for (const auto sampleY : sampleYs) {
        if (isSolidAtWorldPos({leftX, sampleY}, map)) {
            ++leftHits;
        }
        if (isSolidAtWorldPos({rightX, sampleY}, map)) {
            ++rightHits;
        }
    }

    entity.setWallContact(leftHits >= 2, rightHits >= 2);
}

void PhysicsHandler::onSettingsChanged() {
    const auto oldTileSize = _tileSize;
    _tileSize = _settings.getTileSize();

    if (oldTileSize != 0 && _tileSize != 0 && oldTileSize != _tileSize) {
        const auto tileSizeRatio = (static_cast<float>(_tileSize) / oldTileSize);
        _gAcceleration *= tileSizeRatio;
    }
}

bool PhysicsHandler::isSolidAtWorldPos(
    const utils::f2v& worldPos,
    const TileLayer::Grid& map) const {

    if (_tileSize == 0 || worldPos.x < 0.f || worldPos.y < 0.f)
        return false;

    const auto tileSizeF = static_cast<float>(_tileSize);
    const auto tileX = static_cast<int32_t>(std::floor(worldPos.x / tileSizeF));
    const auto tileY = static_cast<int32_t>(std::floor(worldPos.y / tileSizeF));

    return isSolidTileAt(map, tileX, tileY);
}

bool PhysicsHandler::raycast(
    const utils::f2v& origin,
    const utils::f2v& direction,
    float maxDistance,
    const TileLayer::Grid& map,
    collisionHit* outHit) const {

    if (_tileSize == 0 || maxDistance <= 0.f)
        return false;

    auto dir = direction;
    const auto len = dir.length();
    if (len <= std::numeric_limits<float>::epsilon())
        return false;
    dir /= len;

    const auto tryHitAt = [&](float dist) {
        const auto samplePoint = origin + dir * dist;
        if (!isSolidAtWorldPos(samplePoint, map)) {
            return false;
        }
        if (outHit) {
            outHit->point = samplePoint;
            outHit->distance = dist;
            outHit->normal = dir * -1.0f;
        }
        return true;
    };

    const auto stepSize = std::min(kMaxRayStep, static_cast<float>(_tileSize) * kRayStepTileFactor);
    for (auto dist = 0.0f; dist <= maxDistance; dist += stepSize) {
        if (tryHitAt(dist)) {
            return true;
        }
    }

    return tryHitAt(maxDistance);
}

}
