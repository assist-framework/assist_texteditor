#include <assist/visual/widget/TextFileWidget.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/core/model/DataNode.h>

namespace assist::visual {

int defaultWidgets = WidgetFactory::RegisterClass()
.add_data_widget<core::TextFile,TextFileWidget>()
;



}
