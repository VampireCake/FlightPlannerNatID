//
//  Flight Planner - natID aplikacija
//
#include "Application.h"
#include <gui/WinMain.h>

int main(int argc, const char* argv[])
{
    Application app(argc, argv);
    td::String language = app.getProperties()->getValue("translation", "BA");
    language.toUpper();                     // verzija 0.1 je cuvala mala slova
    // Jezik koji nije u DevRes.xml
    const std::string supported = " BA EN DE FR SE LV ";
    if (supported.find(" " + std::string(language.c_str()) + " ") == std::string::npos)
        language = "BA";
    fmt::setLanguage(language);
    app.init(language);
    // natID nema zapis brojeva za svedski i latvijski, pa oni koriste isti kao bosanski
    if (language == td::String("SE") || language == td::String("LV"))
        mu::getMainThreadRegionals()->update(language.c_str(), ',', '.');
    return app.run();
}
