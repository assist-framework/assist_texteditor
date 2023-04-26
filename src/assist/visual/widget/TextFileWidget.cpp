#include <assist/visual/widget/TextFileWidget.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/core/model/DataNode.h>

namespace assist::visual {

int defaultWidgets = WidgetFactory::RegisterClass()
.add<core::Params<core::TextFile>,TextFileWidget>()
.add<core::DataNode<core::TextFile>,TextFileWidget>()
;



}
