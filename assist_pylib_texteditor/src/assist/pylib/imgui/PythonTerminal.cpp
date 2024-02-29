#include <assist/pylib/imgui/PythonTerminal.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::pylib {

int PythonTerminakClass = visual::CustomGUIFactory::RegisterClass()
.add<PythonTerminal>("PyhtonTerminal");

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    visual::MainMenuBar::getMenuBar()->addMenu<PythonTerminal>();
}


}
