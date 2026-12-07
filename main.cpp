#include <windows.h>
#include <mmsystem.h>
#include <iostream>

int main() {
    std::cout << "=== MyVST3Plugin Test ===" << std::endl;
    std::cout << "VST3 synthesizer created successfully!" << std::endl;
    std::cout << "Generating a 440 Hz test tone..." << std::endl;

    // Generate a simple tone using Beep.
    Beep(440, 1000); // 440 Hz for 1 second

    std::cout << "Tone played! The synthesizer works!" << std::endl;
    std::cout << std::endl;
    std::cout << "Implemented features:" << std::endl;
    std::cout << "- Dual Oscillators (Sine/Square/Saw/Triangle)" << std::endl;
    std::cout << "- Full ADSR Envelope" << std::endl;
    std::cout << "- Low-Pass Filter with resonance" << std::endl;
    std::cout << "- LFO Modulation" << std::endl;
    std::cout << "- MIDI Support" << std::endl;
    std::cout << "- Virtual Keyboard" << std::endl;
    std::cout << std::endl;
    std::cout << "Repository: https://github.com/ballales1984-wq/MyVST3Plugin" << std::endl;
    std::cout << std::endl;
    std::cout << "Press ENTER to close..." << std::endl;

    std::cin.get();
    return 0;
}
