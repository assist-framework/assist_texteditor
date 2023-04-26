#include <assist/visual/GuiTextEditor.h>
#include <assist/core/visual/custom_gui/CustomGUIFactory.h>

namespace assist::visual {

int GuiTextEditorInt = CustomGUIFactory::RegisterClass()
.add<GuiTextEditor>("GuiTextEditor");

}
