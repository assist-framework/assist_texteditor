#include <assist/pylib/imgui/PythonExecuteWidget.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/visual/widget/WidgetFactory.h>

namespace assist::pylib {

int pylibstringwidget = assist::visual::WidgetFactory::RegisterClass()
.add_widget<pylib::PyExecuteString, pylib::PythonExecuteStringWidget>()
.add_widget<pylib::PyExecuteFunction, PythonExecuteFunctionWidget>();


}

