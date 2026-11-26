#include <assist/pylib/imgui/PythonTerminal.h>
#include <assist/visual/custom_gui/CustomGUIFactory.h>

namespace assist::pylib {

int PythonTerminakClass = visual::CustomGUIFactory::RegisterClass()
.add<PythonTerminal>("PythonTerminal");

static const bool initPluginAtLoad = []() {
//    visual::MenuBar::SPtr menu = core::RootContext::getRootContext()->internalData().get_or_create<visual::MenuBar>();
//    menu->addMenu<PythonTerminal>();
    visual::MenuBar::getMenu().addItem(visual::BaseMenuBar::SPtr(new MenuPythonTerminal));
    return true;
}();


}
