#include <algorithm>
#include <iostream>
#include <string>

#include "tts.hpp"

namespace {

bool isExitCommand(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                    [](unsigned char c) { return std::tolower(c); });
    return text == "bye" || text == "exit" || text == "quit";
}

} // namespace

int main() {
    TextToSpeech tts;

    std::cout << "Type something to hear it spoken. Type 'bye', 'exit', or 'quit' to stop.\n";

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;
        if (isExitCommand(line)) break;
        if (line.empty()) continue;

        tts.speakAsync(line);
    }

    std::cout << "Goodbye.\n";
    return 0;
}
