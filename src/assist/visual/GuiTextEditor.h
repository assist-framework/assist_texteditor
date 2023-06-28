#pragma once
#include <memory>

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <utility>

#include <assist/core/model/Base.h>
#include <assist/core/visual/custom_gui/BaseCustomGUI.h>
#include <assist/core/visual/widget/WidgetFactory.h>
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
        d_filename.addCallback([this](){
            std::ifstream t(d_filename.getValue());
            std::stringstream buffer;
            buffer << t.rdbuf();
            editor.SetText(buffer.str().c_str());
        });
    }

    void draw() override {
//        const char * fileToEdit = "/home/hadrien/test.cpp";
//        auto cpos = editor.GetCursorPosition();
//        ImGui::Text("");
//        ImGui::Text("%6d/%-6d %6d lines  | %s | %s | %s | %s", cpos.mLine + 1, cpos.mColumn + 1, editor.GetTotalLines(),
//            editor.IsOverwrite() ? "Ovr" : "Ins",
//            editor.CanUndo() ? "*" : " ",
//            editor.GetLanguageDefinition().mName.c_str(), fileToEdit);

        editor.Render("TextEditor");


        std::cout << editor.GetText() << std::endl;
	}

    TextEditor editor;
};

}
