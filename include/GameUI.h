// Declara la presentación de la partida a partir de los datos que entrega Game.
#pragma once
#include "GameTypes.h"
class AssetManager;
class GameUI
{
  public:
    // Representa el estado recibido; las acciones del jugador se procesan en Game.
    void Draw(const AssetManager &assets, const UiSnapshot &ui) const;
    // Áreas compartidas por el dibujo y la detección de clics de Game::HandleInput.
    static Rectangle BasicButton()
    {
        return {945, 198, 287, 171};
    }
    static Rectangle LongButton()
    {
        return {945, 382, 287, 171};
    }
    static Rectangle PauseButton()
    {
        return {1060, 35, 142, 42};
    }
    static Rectangle ActionButton()
    {
        return {470, 465, 340, 64};
    }

  private:
    void Panel(Rectangle rect, Color fill, bool highlighted = false) const;
    void Button(const AssetManager &assets, Rectangle rect, const std::string &label,
                Color fill) const;
};
