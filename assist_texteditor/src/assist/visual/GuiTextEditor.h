#pragma once
#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>
#include <assist/visual/custom_gui/BaseCustomGUI.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/Scheduler.h>
#include <TextEditor.h>
#include <string>
#include <fstream>
#include <streambuf>

namespace assist::visual {

class GuiTextEditor: public BaseCustomGUI {
public:

    Params<std::string> d_filename;

    GuiTextEditor()
    : d_filename(initParams(&d_filename,"filename","filename")) {
//        auto lang = TextEditor::LanguageDefinition::CPlusPlus();
        d_filename.addCallback(std::bind(&GuiTextEditor::load_file,this));
    }

    void load_file() {
        std::ifstream t(d_filename.getValue());
        if (! t.is_open()) return;

        std::stringstream buffer;
        buffer << t.rdbuf();
        m_last_read = std::filesystem::last_write_time(d_filename.getValue());
        editor.SetText(buffer.str().c_str());
    }

    void draw(MainWindow *) override {
//        const char * fileToEdit = "/home/hadrien/test.cpp";
//        auto cpos = editor.GetCursorPosition();
//        ImGui::Text("");
//        ImGui::Text("%6d/%-6d %6d lines  | %s | %s | %s | %s", cpos.mLine + 1, cpos.mColumn + 1, editor.GetTotalLines(),
//            editor.IsOverwrite() ? "Ovr" : "Ins",
//            editor.CanUndo() ? "*" : " ",
//            editor.GetLanguageDefinition().mName.c_str(), fileToEdit);

        if (std::filesystem::exists(d_filename.getValue())) {
            auto r = std::filesystem::last_write_time(d_filename.getValue());
            if (r != m_last_read) load_file();
        }

        editor.Render("TextEditor");
//        std::cout << editor.GetText() << std::endl;
	}

private:
    std::filesystem::file_time_type m_last_read;
    TextEditor editor;
};

}
