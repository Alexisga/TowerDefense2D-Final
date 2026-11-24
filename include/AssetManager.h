// Declara la administración de texturas y fuentes utilizadas por el mapa y la interfaz.
#pragma once
#include "raylib.h"
#include <string>
#include <unordered_map>
class AssetManager
{
  public:
    AssetManager() = default;
    ~AssetManager();
    // Impide copiar los recursos gráficos para evitar liberarlos dos veces.
    AssetManager(const AssetManager &) = delete;
    AssetManager &operator=(const AssetManager &) = delete;
    // Carga recursos con la ventana de Raylib abierta; Unload los libera antes del cierre.
    void Load();
    void Unload();
    // Dibuja el recurso con su proporción original y ancla su base en foot.
    void Sprite(const std::string &name, Vector2 foot, float scale = 1, Color tint = WHITE) const;
    // Selecciona la fuente normal, de título o destacada según los indicadores recibidos.
    void Text(const std::string &text, Vector2 position, float size, Color color,
              bool title = false, bool strong = false) const;
    // Devuelve el ancho en píxeles con la misma fuente y escala usadas al dibujar.
    float TextWidth(const std::string &text, float size, bool title = false,
                    bool strong = false) const;
    // Centra el texto en box considerando el ancho y la altura visible de sus caracteres.
    void CenteredText(const std::string &text, Rectangle box, float size, Color color,
                      bool title = false, bool strong = false) const;
    // Dibuja la textura por nombre ajustada al rectángulo de destino.
    void Texture(const std::string &name, Rectangle destination, Color tint = WHITE) const;
    bool HasTexture(const std::string &name) const;
    int ImportedTextureCount() const
    {
        return importedCount_;
    }

  private:
    std::unordered_map<std::string, Texture2D> textures_;
    Font body_{}, title_{}, strong_{};
    bool ownsBody_ = false, ownsTitle_ = false, ownsStrong_ = false, loaded_ = false;
    int importedCount_ = 0;
    float bodyScale_ = 1, titleScale_ = 1, strongScale_ = 1;
};
