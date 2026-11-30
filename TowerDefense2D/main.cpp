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
    // Busca audio en la carpeta de recursos o en la raiz del repositorio.
    std::filesystem::path audioDir = directory / "audio";
    for (auto candidate = directory; !candidate.empty();)
    {
        if (std::filesystem::is_directory(candidate / "audio"))
        {
            audioDir = candidate / "audio";
            break;
        }
        if (std::filesystem::is_directory(candidate / "assets" / "audio"))
        {
            audioDir = candidate / "assets" / "audio";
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
    InitAudioDevice();
    const bool audioReady = IsAudioDeviceReady();
    Music music{}, combat{};
    bool combatLoaded = false;
    float intensity = 0.0f;
    Sound shot{}, horn{}, hit{};
    bool musicLoaded = false, shotLoaded = false, hornLoaded = false, hitLoaded = false;
    if (audioReady)
    {
        const auto loadEffect = [&](const std::filesystem::path &path, Sound &sound,
                                    float volume, bool &loaded)
        {
            if (!std::filesystem::is_regular_file(path))
                return;
            sound = LoadSound(path.string().c_str());
            loaded = sound.frameCount > 0;
            if (loaded)
                SetSoundVolume(sound, volume);
        };
        const auto musicPath = audioDir / "Loop_The_Bards_Tale.wav";
        if (std::filesystem::is_regular_file(musicPath))
        {
            music = LoadMusicStream(musicPath.string().c_str());
            musicLoaded = music.frameCount > 0;
            if (musicLoaded)
            {
                music.looping = true;
                SetMusicVolume(music, 0.30f);
                PlayMusicStream(music);
            }
        }
        const auto combatPath = audioDir / "combate.wav";
        if (std::filesystem::is_regular_file(combatPath))
        {
            combat = LoadMusicStream(combatPath.string().c_str());
            combatLoaded = combat.frameCount > 0;
            if (combatLoaded)
            {
                combat.looping = true;
                SetMusicVolume(combat, 0.0f);
                PlayMusicStream(combat);
            }
        }
        loadEffect(audioDir / "disparo.wav", shot, 0.55f, shotLoaded);
        if (!shotLoaded)
            loadEffect(audioDir / "sfxmint-impact-bow-20.wav", shot, 0.45f, shotLoaded);
        loadEffect(audioDir / "sfxmint-war-horn-04.wav", horn, 0.55f, hornLoaded);
        // Acepta distintas carpetas creadas al extraer el paquete Kenney.
        std::error_code ec;
        if (std::filesystem::is_directory(audioDir, ec))
        {
            for (std::filesystem::recursive_directory_iterator it(
                     audioDir, std::filesystem::directory_options::skip_permission_denied, ec), end;
                 !ec && it != end; it.increment(ec))
            {
                if (it->path().filename() == "impactGeneric_light_000.ogg")
                {
                    loadEffect(it->path(), hit, 0.40f, hitLoaded);
                    if (hitLoaded)
                        break;
                }
            }
        }
    }
    else
        TraceLog(LOG_WARNING, "AUDIO: Dispositivo no disponible; juego sin sonido.");

    {
        // Este ámbito destruye Game y sus recursos antes del cierre del contexto gráfico.
        Game game; // Objeto
        game.LoadAssets(); // Llama a un método del objeto para cargar los recursos gráficos
        // Cada cuadro procesa la entrada, avanza la simulación y dibuja el resultado.
        while (!WindowShouldClose())
        {
            const auto beforeShots = game.AudioShots();
            const auto beforeHits = game.AudioHits();
            const auto beforeWaves = game.AudioWaves();
            game.HandleInput(); // Procesa las acciones del jugador, como clics, selección de torres y teclas.         
            game.Update(std::min(GetFrameTime(), 0.1f)); // Actualiza la simulación: oleadas, movimientos de enemigos, ataques, daño y condiciones de partida, cuando corresponde.
            const bool paused = game.State() == GameState::PAUSADA;
            const bool fighting = game.State() == GameState::ACTIVA &&
                (!game.Enemies().empty() || game.Waves().Remaining() > 0);
            const float target = fighting ? 1.0f : 0.0f;
            if (!paused)
                intensity += (target - intensity) * std::min(GetFrameTime() * 2.0f, 1.0f);
            const auto updateTrack = [&](Music track, bool loaded, float volume)
            {
                if (!loaded) return;
                if (paused)
                {
                    if (IsMusicStreamPlaying(track)) PauseMusicStream(track);
                }
                else
                {
                    if (!IsMusicStreamPlaying(track)) ResumeMusicStream(track);
                    SetMusicVolume(track, volume);
                    UpdateMusicStream(track);
                }
            };
            updateTrack(music, musicLoaded, combatLoaded ? 0.30f * (1.0f - intensity) : 0.30f);
            updateTrack(combat, combatLoaded, (musicLoaded ? intensity : 1.0f) * 0.36f);
            if (shotLoaded && game.AudioShots() != beforeShots)
            {
                SetSoundPitch(shot, GetRandomValue(92, 108) / 100.0f);
                PlaySound(shot);
            }
            if (hitLoaded && game.AudioHits() != beforeHits)
                PlaySound(hit);
            if (hornLoaded && game.AudioWaves() != beforeWaves)
                PlaySound(horn);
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
    if (musicLoaded)
        UnloadMusicStream(music);
    if (combatLoaded)
        UnloadMusicStream(combat);
    if (shotLoaded)
        UnloadSound(shot);
    if (hornLoaded)
        UnloadSound(horn);
    if (hitLoaded)
        UnloadSound(hit);
    if (audioReady)
        CloseAudioDevice();
    CloseWindow();

    return 0;
}
