#include <assist/pylib/imgui/PythonExecuteWidget.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/visual/widget/WidgetFactory.h>

namespace assist::pylib {

int pylibstringwidget = assist::visual::WidgetFactory::RegisterWidget()
.add<PyScriptWidget>()
.add<PyFileWidget>();


}

