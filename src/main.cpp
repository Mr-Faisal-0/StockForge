#include "stockforge/cli.hpp"
#include "stockforge/config.hpp"

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    try {
        stockforge::CliArgs args = stockforge::parseCliArgs(argc, argv);
        stockforge::StockForgeApp app(args);
        return app.run();
    } catch (const std::exception& ex) {
        std::cerr << "StockForge error: " << ex.what() << "\n";
        return 1;
    }
}
