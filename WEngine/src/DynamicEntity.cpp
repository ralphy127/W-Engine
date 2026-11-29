#include "WEngine/DynamicEntity.h"

#include <algorithm>
#include <stdexcept>
#include <Utils/Colors.h>
#include <Utils/SDLUtils.h>

namespace w_engine {

DynamicEntity::DynamicEntity(Settings& settings, const Config& config) 
    : Drawable(settings, config),
      _maxHealth(config.maxHealth),
      _defaultSpeed(config.defaultSpeed),
      _sprintSpeed(config.sprintSpeed),
      _defaultJumpVy(config.defaultJumpVy) {

    capHealthIfNeeded(config.health > 0.f ? config.health : _maxHealth);

    const auto size = getSize();
    const auto barHeight = getTileSize() > 0 ? (getTileSize() * 0.16f) : 5.f;
    _healthBarSize = {size.x * 0.95f, std::max(4.f, barHeight)};
    updateHealthBar();
}

void DynamicEntity::update(float deltaTime) {
    if (_invulnerabilityTimer > 0.f) {
        _invulnerabilityTimer = std::max(0.f, _invulnerabilityTimer - deltaTime);
    }

    handleAttack();
    calculateWeaponHitbox();
    updateHealthBar();

    if (isDead()) 
        handleDeath();
}

void DynamicEntity::applyMovement(float deltaTime) {
    setPos(getPos() + utils::f2v(_vel.x * deltaTime, _vel.y * deltaTime));
}

void DynamicEntity::setWallContact(bool onLeftWall, bool onRightWall) {
    _onLeftWall = onLeftWall;
    _onRightWall = onRightWall;
}

void DynamicEntity::setDefaultMaxFallSpeed(float maxSpeed) {
    _defaultMaxFallSpeed = maxSpeed;
    _maxFallSpeed = maxSpeed;
}

void DynamicEntity::setMaxHealth(float maxHealth) {
    _maxHealth = maxHealth;
    capHealthIfNeeded(_health);
}

void DynamicEntity::setDefaultSpeed(float speed) {
    if (speed > 0.f) {
        _defaultSpeed = speed;
    }
}

void DynamicEntity::addAtack(const AttackData& attack) {
    addAttack(attack);
}

void DynamicEntity::jump() {
    if (_onGround) {
        _vel.y = -_defaultJumpVy;
        _onGround = false;
    }
}

void DynamicEntity::capHealthIfNeeded(float health) {
    if (health > _maxHealth) {
        _health = _maxHealth;
    }
    else if (health < 0.f) {
        _health = 0.f;
    }
    else {
        _health = health;
    }
}

const AttackData& DynamicEntity::getCurrentAttackDataView() const {
    if (!_currentAttack.has_value())
        throw std::runtime_error("Entity is not performing an attack");

    return _attacks.at(_currentAttack.value());
}

bool DynamicEntity::isAttackOnCooldown(AttackId id) const {
    const auto it = _attackCooldownEndTimes.find(id);
    return it != _attackCooldownEndTimes.end() && Clock::getTime() < it->second;
}

bool DynamicEntity::canPerformAttack(AttackId id) const {
    if (isAttackOnCooldown(id))
        return false;

    if (!_currentAttack.has_value())
        return true;

    if (*_currentAttack != id)
        return false;

    const auto& curr = _attacks.at(*_currentAttack);
    const auto earlyWin = curr.earlyChainWindow.value_or(Clock::Type::duration::zero());
    return (Clock::getTime() - _lastAttackStartTime + earlyWin) >= curr.duration;
}

void DynamicEntity::performAttack(AttackId id) {
    if (!canPerformAttack(id))
        return;

    const auto it = _attacks.find(id);
    if (it == _attacks.cend())
        throw std::runtime_error("Tried to perform attack of unknown id: " + std::to_string(id));

    const auto now = Clock::getTime();
    _currentAttack = id;
    _lastAttackStartTime = now;
    _alreadyHitThisAttack.clear();

    if (it->second.cooldown.has_value() && *it->second.cooldown > Clock::Type::duration::zero()) {
        const auto earlyWin = it->second.earlyChainWindow.value_or(Clock::Type::duration::zero());
        const auto effectiveCooldown = (*it->second.cooldown > earlyWin)
            ? (*it->second.cooldown - earlyWin)
            : Clock::Type::duration::zero();
        _attackCooldownEndTimes[id] = now + effectiveCooldown;
    }

    calculateWeaponHitbox();
    onAttackStarted(it->second);
}

void DynamicEntity::redirectCurrentAttack(AttackId newId) {
    if (!_currentAttack.has_value() || *_currentAttack == newId)
        return;

    const auto it = _attacks.find(newId);
    if (it == _attacks.cend()) {
        throw std::runtime_error(
            "Tried to redirect to attack of unknown id: " + std::to_string(newId));
    }

    const auto oldId = *_currentAttack;
    _currentAttack = newId;

    const auto cdIt = _attackCooldownEndTimes.find(oldId);
    if (cdIt != _attackCooldownEndTimes.end()) {
        _attackCooldownEndTimes[newId] = cdIt->second;
        _attackCooldownEndTimes.erase(cdIt);
    }

    calculateWeaponHitbox();
}

void DynamicEntity::cancelAttack() {
    _currentAttack.reset();
    _weaponHitbox.reset();
}

void DynamicEntity::handleAttack() {
    if (!_currentAttack.has_value())
        return;

    const auto& attack = _attacks.at(*_currentAttack);
    if (Clock::getTime() - _lastAttackStartTime >= attack.duration) {
        _currentAttack = std::nullopt;
        _weaponHitbox.reset();
    }
}

void DynamicEntity::calculateWeaponHitbox() {
    if (!_currentAttack.has_value()) {
        _weaponHitbox.reset();
        return;
    }

    const auto it = _attacks.find(_currentAttack.value());
    if (it == _attacks.end())
        throw std::runtime_error(std::string("AttackData of attackId: ") +
            std::to_string(_currentAttack.value()) + " not found");

    const auto& attack = it->second;
    const auto elapsed = Clock::getTime() - _lastAttackStartTime;
    if ((attack.activeStart.has_value() && elapsed < *attack.activeStart) ||
        (attack.activeEnd.has_value() && elapsed >= *attack.activeEnd)) {
        _weaponHitbox.reset();
        return;
    }

    const auto posOffset = getDirection() == Direction::Right ?
                           attack.offsetRight : attack.offsetLeft;
    const auto weaponSize = attack.size;
    const auto pos = getPos();

    _weaponHitbox = {
        pos.x + posOffset.x,
        pos.y + posOffset.y,
        weaponSize.x,
        weaponSize.y
    };
}

void DynamicEntity::updateHealthBar() {
    const auto pos = getPos();
    const auto size = getSize();
    const auto offsetY = getTileSize() > 0 ? (getTileSize() * 0.25f) : 10.f;

    _healthBarPos = {pos.x + 0.5f * size.x - 0.5f * _healthBarSize.x, pos.y - offsetY};
}

void DynamicEntity::renderEntityHitbox(SDL_Renderer& renderer, Camera& camera) const {
    const auto entityRect = camera.worldToViewport(getPos(), getSize());
    utils::SDLUtils::setRenderDrawColor(renderer, utils::colors::red);
    SDL_RenderDrawRect(&renderer, &entityRect);
}

void DynamicEntity::renderTextureHitbox(
    SDL_Renderer& renderer,
    Camera& camera,
    const SDL_Rect& textureRect) const {

    static_cast<void>(camera); // TODO camera not needed?
    utils::SDLUtils::setRenderDrawColor(renderer, utils::colors::grey);
    SDL_RenderDrawRect(&renderer, &textureRect);
}

void DynamicEntity::renderWeaponHitbox(SDL_Renderer& renderer, Camera& camera) const {
    if (!_currentAttack.has_value() || !_weaponHitbox.has_value())
        return;

    const auto weaponHitbox = camera.worldToViewport(
        {_weaponHitbox->x, _weaponHitbox->y},
        {_weaponHitbox->w, _weaponHitbox->h}
    );

    utils::SDLUtils::setRenderDrawColor(renderer, utils::colors::green);
    SDL_RenderDrawRect(&renderer, &weaponHitbox);
}

void DynamicEntity::renderHealthBar(SDL_Renderer& renderer, Camera& camera) const {
    const auto hpPercent = getHealth() / getMaxHealth();
    const auto backgroundRect = camera.worldToViewport(_healthBarPos, _healthBarSize);

    utils::SDLUtils::setRenderDrawColor(renderer, utils::colors::dark_grey);
    SDL_RenderFillRect(&renderer, &backgroundRect);

    auto barRect = backgroundRect;
    barRect.w = static_cast<int>(hpPercent * backgroundRect.w);

    auto barColor = utils::colors::red;
    if (isHealthy()) {
        barColor = utils::colors::green;
    } else if (isWounded()) {
        barColor = utils::colors::orange;
    }
    utils::SDLUtils::setRenderDrawColor(renderer, barColor);
    SDL_RenderFillRect(&renderer, &barRect);
}

void DynamicEntity::move(Direction moveDir) {
    _vel.x = static_cast<float>(directionSign(moveDir)) * _defaultSpeed;
}

}
