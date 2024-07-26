#pragma once

#include <assist/core/type/Vec.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/Context.h>
#include <assist/pylib/task/PyExecuteString.h>
#include <TextEditor.h>
#include <assist/pylib/task/PyExecuteFunction.h>

#define BUFFER_SIZE 4086

namespace assist::pylib {

class PythonExecuteStringWidget : public visual::TBaseWidget<PyExecuteString> {
public:

    PythonExecuteStringWidget(core::Base::SPtr d)
    : visual::TBaseWidget<PyExecuteString>(d)
    , m_nmodifs(0) {}


    void draw(float w, float h) {
        editor.Render("TextEditor",ImVec2(w,h));
    }

    void update_widget() {
        PyExecuteString * node = getThis();
        if (editor.IsTextChanged()) {
            node->d_string.setValue(editor.GetText());
        } else if (node->d_string.getNumberOfModification() != m_nmodifs) {
            editor.SetText(node->d_string.getValue().c_str());
        }

        m_nmodifs = node->d_string.getNumberOfModification();
    }

private:
    TextEditor editor;
    unsigned m_nmodifs;
};


class PythonExecuteFunctionWidget : public visual::TBaseWidget<PyExecuteFunction> {
public:

    PythonExecuteFunctionWidget(core::Base::SPtr d)
    : visual::TBaseWidget<PyExecuteFunction>(d)
    , m_nmodifs(0) {}


    void draw(float w, float h) {
        ImGui::Text("%s",getThis()->getHeader().c_str());
        editor.Render("TextEditor",ImVec2(w,h));
    }

    void update_widget() {
        PyExecuteFunction * node = getThis();
        if (editor.IsTextChanged()) {
            node->d_string.setValue(editor.GetText());
        } else if (node->d_string.getNumberOfModification() != m_nmodifs) {
            editor.SetText(node->d_string.getValue().c_str());
        }

        m_nmodifs = node->d_string.getNumberOfModification();
    }

private:
    TextEditor editor;
    unsigned m_nmodifs;
};

}
