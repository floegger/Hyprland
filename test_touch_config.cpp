/**
 * Test harness for touch gesture configuration
 * This can be compiled separately to verify config value parsing
 */
#include "src/config/values/ConfigValues.hpp"
#include "src/config/ConfigValue.hpp"

int main() {
    // Initialize the config system (simplified for testing)

    // Test touch gesture configuration values
    static auto POVERVIEW_FINGERS    = CConfigValue<Config::INTEGER>("touch:gestures:overview_fingers");
    static auto POSK_FINGERS         = CConfigValue<Config::INTEGER>("touch:gestures:osk_toggle_fingers");
    static auto PWORKSPACE_SWIPES    = CConfigValue<Config::BOOL>("touch:gestures:workspace_swipe_enabled");
    static auto PWINDOW_MGMT_FINGERS = CConfigValue<Config::INTEGER>("touch:gestures:window_management_fingers");

    std::cout << "Overview gesture fingers: " << *POVERVIEW_FINGERS << std::endl;
    std::cout << "OSK toggle fingers: " << *POSK_FINGERS << std::endl;
    std::cout << "Workspace swipe enabled: " << (*PWORKSPACE_SWIPES ? "true" : "false") << std::endl;
    std::cout << "Window management fingers: " << *PWINDOW_MGMT_FINGERS << std::endl;

    return 0;
}
