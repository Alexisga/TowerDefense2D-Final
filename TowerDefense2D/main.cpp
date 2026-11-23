// Inicia Raylib y ejecuta el ciclo de entrada, actualización y dibujo del juego.

#include "Game.h"
#include <algorithm>

// Resuelve los recursos, abre la ventana y mantiene el juego activo hasta que se cierre.
int main()
{
    // El paquete usa assets junto al EXE. Visual Studio puede generar el EXE
    // en x64/Debug o en TowerDefense2D/x64/Debug: no asumir una profundidad fija.
    // Busca dónde se encuentran los archivos necesarios para ejecutar el juego.
    auto directory = std::filesystem::path(GetApplicationDirectory());
    for (auto candidate = directory; !candidate.empty();)
    {
        const bool besideExecutable = candidate == directory;
        const bool projectRoot = std::filesystem::exists(candidate / "TowerDefense2D.slnx");
        if ((besideExecutable || projectRoot) &&
            std::filesystem::is_directory(candidate / "assets"))
        {
            directory = std::filesystem::weakly_canonical(candidate);
            break;
        }
        const auto parent = candidate.parent_path();
        if (parent == candidate)
            break;
        candidate = parent;
    }
    std::filesystem::current_path(directory);
    TraceLog(LOG_INFO, "PATH: Recursos y datos: %s", directory.string().c_str());
    // Configura Raylib antes de crear la ventana y de cargar recursos gráficos.
    SetConfigFlags(FLAG_MSAA_4X_HINT); // Solicita suavizado de bordes gráficos mediante MSAA 4x.
    InitWindow(1280, 720, "Tower Defense 2D");

    SetExitKey(KEY_NULL); // Esc cancela la construcción; la X cierra la ventana.
    SetTargetFPS(60);

    {
        // Este ámbito destruye Game y sus recursos antes del cierre del contexto gráfico.
        Game game; // Objeto
        game.LoadAssets(); // Llama a un método del objeto para cargar los recursos gráficos
        // Cada cuadro procesa la entrada, avanza la simulación y dibuja el resultado.
        while (!WindowShouldClose())
        {
            game.HandleInput(); // Procesa las acciones del jugador, como clics, selección de torres y teclas.         
            game.Update(std::min(GetFrameTime(), 0.1f)); // Actualiza la simulación: oleadas, movimientos de enemigos, ataques, daño y condiciones de partida, cuando corresponde.
            BeginDrawing(); // Dibuja el estado actual del videojuego entre BeginDrawing() y EndDrawing().
            game.Draw(); 
            EndDrawing();
            if (IsKeyPressed(KEY_F12))
            {
                std::filesystem::create_directories("data");
                TakeScreenshot("data/captura.png");
            }
        }
    }

    // Cierra Raylib después de liberar los recursos de Game.
    CloseWindow();

    return 0;
}
