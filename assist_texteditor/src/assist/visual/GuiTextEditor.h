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
#ifdef NOINPUT
        d_filename.add_callback(std::bind(&GuiTextEditor::load_file,this));
#endif
    }

    void load_file() {
        std::ifstream t(d_filename.getValue());
        if (! t.is_open()) return;

        std::stringstream buffer;
        buffer << t.rdbuf();
        m_last_read = std::filesystem::last_write_time(d_filename.getValue());
        m_edited = false;
        editor.SetText(buffer.str().c_str());
        t.close();;

    }

    void save_file() {
        std::ofstream t(d_filename.getValue());
        if (! t.is_open()) return;

        t<<editor.GetText();
        m_last_read = std::filesystem::last_write_time(d_filename.getValue());
        m_edited = false;
        t.close();;
    }

    void draw(MainWindow *) override {
//        const char * fileToEdit = "/home/hadrien/test.cpp";
//        auto cpos = editor.GetCursorPosition();
//        ImGui::Text("");
//        ImGui::Text("%6d/%-6d %6d lines  | %s | %s | %s | %s", cpos.mLine + 1, cpos.mColumn + 1, editor.GetTotalLines(),
//            editor.IsOverwrite() ? "Ovr" : "Ins",
//            editor.CanUndo() ? "*" : " ",
//            editor.GetLanguageDefinition().mName.c_str(), fileToEdit);

        // ImGuiID id((size_t) this);
        // ImGui::PushID(id);
        ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_MenuBar;
        float height = ImGui::GetFrameHeight();
        if (ImGui::BeginViewportSideBar("##SecondaryMenuBar", NULL, ImGuiDir_Down, height, window_flags)) {
            if (ImGui::BeginMenuBar()) {
                if (ImGui::BeginMenu("File")) {
                    if (ImGui::MenuItem("Reload"))
                    {
                        load_file();
                    }

                    if (ImGui::MenuItem("Save"))
                    {
                        save_file();
                    }

                    ImGui::EndMenu();
                }
                std::string fn = d_filename.getValue().c_str();
                if (m_edited) ImGui::TextColored(ImVec4(255,0,0,255),"%s",fn.c_str());
                else ImGui::TextColored(ImVec4(0,255,0,255),"%s",fn.c_str());

                ImGui::EndMenuBar();
            }
        }
        // ImGui::PopID();
        ImGui::End();

        if (std::filesystem::exists(d_filename.getValue())) {
            auto r = std::filesystem::last_write_time(d_filename.getValue());
            if (r != m_last_read) m_edited = true;
        }

        editor.Render("TextEditor");
        if (editor.IsTextChanged()) m_edited = true;
//        std::cout << editor.GetText() << std::endl;
    }

    void testKeys() override {
        if(testCtrl_plus_Key(ImGuiKey_S)) {
            save_file();
        }
    }

private:
    std::filesystem::file_time_type m_last_read;
    TextEditor editor;
    bool m_edited;
};

}
