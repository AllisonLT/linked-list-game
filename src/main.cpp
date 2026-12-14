#include "core/Application.hpp"
#include "core/SplashScreen.hpp"
#include <exception>
#include <iostream>

int main() {
    try {
        game::core::SplashScreen splash;
        game::core::Application app(&splash);
        splash.close();
        return app.run();
    } catch (const std::exception& error) {
        std::cerr << "Application startup failed: " << error.what() << '\n';
        return 1;
    }
}
