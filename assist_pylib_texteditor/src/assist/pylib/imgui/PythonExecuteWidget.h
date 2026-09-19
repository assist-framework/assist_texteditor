#pragma once

#include <assist/core/type/Vec.h>
#include <assist/visual/widget/WidgetData.h>
#include <assist/visual/custom_gui/MainMenuBar.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/Context.h>
#include <TextEditor.h>
#include <assist/pylib/task/PyScript.h>
#include <assist/pylib/task/PyExecuteFile.h>

#define BUFFER_SIZE 4086

namespace assist::pylib {

class PyScriptWidget : public visual::TBaseWidget<PyScript> {
public:

    PyScriptWidget(core::Base * d)
    : visual::TBaseWidget<PyScript>(d)
    {
        PyScript * node = getThis();
        editor.SetText(node->d_string.getValue().c_str());
    }


    void draw(float w, float h) override {
        ImGui::Text("%s",getThis()->getHeader().c_str());
        editor.Render("TextEditor",ImVec2(w,h));

        if (editor.IsTextChanged()) {
            PyScript * node = getThis();
            node->d_string.setValue(editor.GetText());
        }
    }

private:
    TextEditor editor;
};

class PyFileWidget : public visual::TBaseWidget<PyExecuteFile> {
public:

    PyFileWidget(core::Base * d)
    : visual::TBaseWidget<PyExecuteFile>(d)
    , m_nmodifs(0) {}


    void draw(float w, float h) override {
        if (m_nmodifs != getThis()->d_filename.getNbModification()) {
            m_nmodifs = getThis()->d_filename.getNbModification();

            const std::string & path = getThis()->d_filename.getValue().getFullPath();
            if (path.empty()) return;

            // Read the Python file content
            std::ifstream file(path);
            if (!file.is_open()) return;

            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string script = buffer.str();
            file.close();

            if (script.empty()) return;

            editor.SetText(script.c_str());
            editor.SetReadOnly(true);
        }

        editor.Render("TextEditor",ImVec2(w,h));
    }

private:
    TextEditor editor;
    unsigned m_nmodifs;
};

}
