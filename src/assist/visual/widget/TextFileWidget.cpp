#include <assist/visual/widget/TextFileWidget.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/core/model/DataNode.h>

namespace assist::visual {

int defaultWidgets = WidgetFactory::RegisterClass()
.add_widget<core::TextFile,TextFileWidget>()
;



}
