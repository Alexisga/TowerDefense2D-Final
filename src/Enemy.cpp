// Implementa el avance por la ruta, la recepción de daño y el dibujo del enemigo.
#include "Enemy.h"
#include "AssetManager.h"
#include <algorithm>
#include <cmath>
// Normaliza vida, velocidad, recompensa y daño al crear un enemigo.
Enemy::Enemy(int id, Vector2 start, int life, float speed, int reward, int damage)
    : id_(id), life_(std::max(1, life)), maxLife_(life_), reward_(std::max(0, reward)),
      baseDamage_(std::max(0, damage)), position_(start), speed_(std::max(0.0f, speed))
{
}
// Consume la distancia correspondiente a dt y avanza entre los puntos de la ruta.
void Enemy::Update(float dt, const std::vector<Vector2> &route)
{
    if (!Active() || route.empty())
        return;
    float remaining = std::max(0.0f, dt) * speed_;
    // Consumir la distancia sobrante evita saltos o desvíos en las esquinas.
    while (waypoint_ < route.size())
    {
        Vector2 target = route[waypoint_];
        float d = std::sqrt(DistanceSquared(position_, target));
        if (d > remaining && d > 0)
        {
            position_.x += (target.x - position_.x) * remaining / d;
            position_.y += (target.y - position_.y) * remaining / d;
            return;
        }
        position_ = target;
        remaining -= d;
        ++waypoint_;
    }
    state_ = EnemyState::Escaped;
}
// Ignora enemigos inactivos y limita la vida a cero; Game resuelve la recompensa.
void Enemy::TakeDamage(int damage)
{
    if (!Active())
        return;
    life_ = std::max(0, life_ - std::max(0, damage));
    if (life_ == 0)
        state_ = EnemyState::Killed;
}
// La oscilación visual usa el tiempo activo sin modificar la posición del recorrido.
void Enemy::Draw(const AssetManager &a, float t) const
{
    if (!Active())
        return;
    a.Sprite("enemy", {position_.x, position_.y + std::sin(t * 9 + id_) * 1.5f}, 1);
    DrawRectangle(static_cast<int>(position_.x) - 17, static_cast<int>(position_.y) - 32, 34, 5,
                  Color{31, 36, 26, 255});
    DrawRectangle(static_cast<int>(position_.x) - 16, static_cast<int>(position_.y) - 31,
                  static_cast<int>(32.0f * life_ / maxLife_), 3, Color{120, 190, 101, 255});
}
