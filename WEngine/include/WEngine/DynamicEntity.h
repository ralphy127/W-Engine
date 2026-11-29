#pragma once

#include <chrono>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include "WEngine/Clock.h"
#include "WEngine/Drawable.h"
#include "WEngine/IUpdatable.h"
#include "WEngine/SpriteData.h"

namespace w_engine {

using AttackId = uint8_t;

/// @brief Data structure defining attack properties and behavior.
struct AttackData {
    AttackId id;                                  ///< Unique attack identifier.
    float damage;                                 ///< Damage dealt by this attack.
    /// How long attack lasts (zero = derive from sprite animation).
    std::chrono::steady_clock::duration duration;
    utils::f2v offsetRight;                       ///< Hitbox offset when facing right.
    utils::f2v offsetLeft;                        ///< Hitbox offset when facing left.
    utils::f2v size;                              ///< Hitbox dimensions (width, height).
    /// Animation to play during attack (if sprite-based).
    AnimationId animationId;
    std::function<void()> onHit;                  ///< Callback executed on successful hit.
    std::optional<std::string> sourceTag;         ///< Optional tag for attack source.
    /// Cooldown from attack start (nullopt = sync to sprite animation duration).
    std::optional<Clock::Type::duration> cooldown;
    /// Final recovery window where next attack can trigger before current ends.
    std::optional<Clock::Type::duration> earlyChainWindow;
    /// Delay from attack start before weapon hitbox activates (nullopt = immediate).
    std::optional<Clock::Type::duration> activeStart;
    /// Elapsed time from attack start when weapon hitbox deactivates (nullopt = full duration).
    std::optional<Clock::Type::duration> activeEnd;
};

/// @brief Abstract class representing movable, updatable, and combat-capable entity.
class DynamicEntity : public Drawable, public IUpdatable {
public:
    /// @brief Configuration struct used to initialize a DynamicEntity.
    struct Config : Drawable::Config {
        float maxHealth;     ///< Maximum health points.
        float health;        ///< Current health points.
        float defaultSpeed;  ///< Default movement speed.
        float sprintSpeed;   ///< Speed used when sprinting.
        float defaultJumpVy; ///< Default initial vertical jumping speed.
    };

    DynamicEntity(Settings&, const Config&);

    /// @brief Updates entity's logic, attacks, health bar, and invulnerability timers.
    void update(float deltaTime) override;

    /// @brief Applies the movement to entity based on its current velocity.
    void applyMovement(float deltaTime);

    utils::f2v getVel() const { return _vel; }
    void setVel(utils::f2v vel) { _vel = vel; }

    bool isOnGround() const { return _onGround; }
    void setOnGround(bool onGround) { _onGround = onGround; }

    bool isOnWall() const { return _onLeftWall || _onRightWall; }
    bool isOnLeftWall() const { return _onLeftWall; }
    bool isOnRightWall() const { return _onRightWall; }
    int8_t getWallDirection() const { return _onRightWall ? 1 : (_onLeftWall ? -1 : 0); }
    void setWallContact(bool onLeftWall, bool onRightWall);

    float getMaxFallSpeed() const { return _maxFallSpeed; }
    void setMaxFallSpeed(float maxSpeed) { _maxFallSpeed = maxSpeed; }
    void setDefaultMaxFallSpeed(float maxSpeed);
    void resetMaxFallSpeed() { _maxFallSpeed = _defaultMaxFallSpeed; }

    bool isGravityEnabled() const { return _gravityEnabled; }
    void setGravityEnabled(bool enabled) { _gravityEnabled = enabled; }

    bool showsHealthBar() const { return _showHealthBar; }
    void setShowHealthBar(bool show) { _showHealthBar = show; }

    bool isInvulnerable() const { return _invulnerabilityTimer > 0.f; }
    float getInvulnerabilityTimer() const { return _invulnerabilityTimer; }
    void setInvulnerabilityTimer(float duration) { _invulnerabilityTimer = duration; }

    float getHealth() const { return _health; }
    void setHealth(float health) { capHealthIfNeeded(health); }
    void changeHealth(float health) { capHealthIfNeeded(_health + health); }
    void setHealthToFull() { _health = _maxHealth; }
    virtual void dealDamage(float damage) { capHealthIfNeeded(_health - damage); }
    void heal(float health) { capHealthIfNeeded(_health + health); }

    float getMaxHealth() const { return _maxHealth; }
    void setMaxHealth(float maxHealth);

    bool isDead() const { return _health <= 0.f; }
    bool isCritical() const { return _health > 0 && _health <= _maxHealth / 3; }
    bool isWounded() const { return _health > _maxHealth / 3 && _health <= _maxHealth / 3 * 2; }
    bool isHealthy() const { return _health > _maxHealth / 3 * 2; }

    float getDefaultSpeed() const { return _defaultSpeed; }
    void setDefaultSpeed(float speed);

    float getSprintSpeed() const { return _sprintSpeed; }
    float getDefaultJumpVy() const { return _defaultJumpVy; }

    bool isAttacking() const { return _currentAttack.has_value(); }
    bool isAttackOnCooldown(AttackId id) const;
    bool canPerformAttack(AttackId id) const;
    std::optional<AttackId> getAttackId() const { return _currentAttack; }
    std::optional<SDL_FRect> getWeaponHitbox() const { return _weaponHitbox; }
    bool isWeaponHitboxActive() const { return _weaponHitbox.has_value(); }
    const AttackData& getCurrentAttackDataView() const;

    bool registerHit(Entity::Id target) { return _alreadyHitThisAttack.insert(target).second; }
    bool hasHitAnythingThisAttack() const { return !_alreadyHitThisAttack.empty(); }

protected:
    /// @brief Death handler, does nothing by default.
    virtual void handleDeath() {}

    /// @brief Hook invoked when an attack starts (overridden to switch sprite animation).
    virtual void onAttackStarted(const AttackData&) {}

    virtual void addAttack(const AttackData& attack) { _attacks[attack.id] = attack; }
    void addAtack(const AttackData& attack); // Alias for backward compatibility
    void performAttack(AttackId id);
    void redirectCurrentAttack(AttackId newId);
    void cancelAttack();
    void resetAttackCooldowns() { _attackCooldownEndTimes.clear(); }
    void handleAttack();
    void calculateWeaponHitbox();
    void updateHealthBar();

    /// @brief Renders the entity's main hitbox (red rectangle).
    void renderEntityHitbox(SDL_Renderer&, Camera&) const;

    /// @brief Renders the entity's texture hitbox (grey rectangle).
    void renderTextureHitbox(SDL_Renderer&, Camera&, const SDL_Rect& textureRect) const;

    /// @brief Renders the weapon's hitbox during attacks (green rectangle).
    void renderWeaponHitbox(SDL_Renderer& renderer, Camera& camera) const;

    /// @brief Renders floating health bar above the entity.
    void renderHealthBar(SDL_Renderer&, Camera&) const;
    
    /// @brief Moves the entity based on direction and default speed.
    void move() { _vel.x = getDirectionMultiplicator() * _defaultSpeed; }

    /// @brief Moves the entity horizontally along moveDir without altering sprite facing direction.
    void move(Direction moveDir);

    /// @brief Moves the entity based on direction and sprint speed.
    void sprint() { _vel.x = getDirectionMultiplicator() * _sprintSpeed; }

    /// @brief Stops horizontal movement.
    void stop() { _vel.x = 0.f; }

    /// @brief Jumps if possible with default jumping speed.
    void jump();

private:
    /// @brief Makes sure health is between 0 and max health.
    void capHealthIfNeeded(float health);

    float _health{};       ///< Current health.
    float _maxHealth;      ///< Maximum health.
    float _defaultSpeed;   ///< Normal movement speed.
    float _sprintSpeed;    ///< Sprint movement speed.
    float _defaultJumpVy;  ///< Initial vertical jumping speed.
    utils::f2v _vel{};          ///< Current velocity.
    bool _onGround{};           ///< True if entity is on ground.
    bool _onLeftWall{};         ///< True if entity is touching a solid wall on the left.
    bool _onRightWall{};        ///< True if entity is touching a solid wall on the right.
    /// Default terminal downward velocity [px/s].
    float _defaultMaxFallSpeed{std::numeric_limits<float>::max()};
    /// Active downward velocity cap [px/s].
    float _maxFallSpeed{std::numeric_limits<float>::max()};
    bool _gravityEnabled{true}; ///< True if PhysicsHandler should apply gravity.
    bool _showHealthBar{true};  ///< True if floating health bar should be rendered.
    float _invulnerabilityTimer{0.f}; ///< Remaining invulnerability time [s].

    /// Available attacks mapped by ID.
    std::unordered_map<AttackId, AttackData> _attacks{};
    /// Per-attack cooldown expiration timestamps.
    std::unordered_map<AttackId, Clock::Type::time_point> _attackCooldownEndTimes{};
    std::optional<AttackId> _currentAttack{};               ///< Currently active attack ID.
    std::optional<SDL_FRect> _weaponHitbox{};               ///< Current weapon collision area.
    Clock::Type::time_point _lastAttackStartTime{};         ///< When current attack started.
    std::unordered_set<Entity::Id> _alreadyHitThisAttack{}; ///< Entities hit by current attack.
    utils::f2v _healthBarPos{};                             ///< Health bar world position.
    utils::f2v _healthBarSize{};                            ///< Health bar dimensions.
};

}
