// Declara un disparo que sigue a un enemigo identificado por su número.
#pragma once
#include "Enemy.h"
class Projectile
{
  public:
    // Recibe el origen, el identificador del objetivo, el daño y la velocidad en píxeles por segundo.
    Projectile(Vector2 start, int targetId, int damage, float speed = 400);
    // Busca al objetivo, avanza según dt y aplica daño una sola vez al impactar.
    void Update(float dt, std::vector<Enemy> &enemies);
    // Orienta la flecha mediante su desplazamiento entre la posición anterior y la actual.
    void Draw() const;
    bool Active() const
    {
        return active_;
    }
    bool Hit() const { return hit_; }
    Vector2 Position() const
    {
        return position_;
    }
    int TargetId() const
    {
        return targetId_;
    }

  private:
    Vector2 position_, previous_;
    int targetId_, damage_;
    float speed_;
    bool active_ = true;
    bool hit_ = false;
};
