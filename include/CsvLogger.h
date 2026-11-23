// Declara el registro acumulativo de eventos; el CSV no permite reanudar partidas.
#pragma once
#include "GameTypes.h"
#include <filesystem>
class CsvLogger
{
  public:
    explicit CsvLogger(std::filesystem::path path = "data/eventos.csv");
    // Añade un evento; devuelve false y conserva el motivo en Error si falla la escritura.
    bool Write(const LogEvent &event);
    const std::string &Error() const
    {
        return error_;
    }
    // Protege los campos que contienen comas, comillas o saltos de línea.
    static std::string Escape(const std::string &value);
    // Combina el reloj y un contador local para distinguir las partidas.
    static std::string NewMatchId();
    // Devuelve la fecha y hora UTC para el registro de eventos.
    static std::string Timestamp();
    static const char *Header();

  private:
    std::filesystem::path path_;
    std::string error_;
};
