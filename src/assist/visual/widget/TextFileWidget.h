#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <map>
#include <set>
#include <memory>
#include <assist/core/visual/imgui.h>
#include <assist/core/type/TextFile.h>
#include <imfilebrowser.h>
#include <assist/core/visual/widget/WidgetFactory.h>
#include <assist/core/model/DataNode.h>
#include <assist/visual/GuiTextEditor.h>
#include <assist/core/visual/ImExternalWindow.h>


namespace assist::visual {


class ImMainWindowEditor : public BaseImExternalMainWindow, public core::DataListener {
public:

    ImMainWindowEditor(const char * filename, core::BaseTDataContainer<core::TextFile> * d, bool * o)
    : BaseImExternalMainWindow(filename)
    , m_data(d)
    , m_open(o) {
        editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
        m_data->addListener(this);
        reload_data();
    }

    virtual ~ImMainWindowEditor() {
        // if data == NULL the data is already deleted
        if (m_data) {
            *m_open = false;
            m_data->delListener(this);
        }
    }

    virtual void internal_draw() {
        auto & io = ImGui::GetIO();
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S)) {
            save_to_file();
            return;
        }
        if (m_text_changed && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_A)) {
            apply_to_data();
            return;
        }
        if (m_data_changed && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_R)) {
            reload_data();
            return;
        }

        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::MenuItem("Save to file")) {
                save_to_file();
            }

            if (m_text_changed && ImGui::MenuItem("Apply to Data")) {
                apply_to_data();
            }

            if (m_data_changed && ImGui::MenuItem("Reload Data")) {
                reload_data();
            }

            ImGui::EndMainMenuBar();
        }

        ImGui::SetCursorPosY(20);
        editor.Render("TextEditor");

        if (editor.IsTextChanged()) {
            m_text_changed = true;
        }
    }

    void reload_data() {
        editor.SetText(m_data->getValue().getText());
        m_data_changed = false;
        m_text_changed = false;
    }

    void apply_to_data() {
        core::TextFile & data = m_data->beginEdit();
        data.setText(editor.GetText());
        m_data->endEdit();
        m_data_changed = false;
        m_text_changed = false;
    }

    void save_to_file() {
        std::ofstream file(m_data->getValue().getPath().c_str());
        if (file.is_open())
            file << editor.GetText();
        else
            std::cerr << "Cannot write in file " << m_data->getValue().getPath().c_str() << std::endl;
    }

    bool internal_init() {
        return true;
    }

    void notify_data(core::TaskEvent::UPtr& ) {
        m_data_changed = true;
    }

    void notify_data_deleted(core::BaseDataContainer *) {
        m_data->delListener(this);
        m_data = NULL;
        close_window();
    }

private:
    TextEditor editor;
    core::BaseTDataContainer<core::TextFile> * m_data;
    bool * m_open;
    bool m_data_changed,m_text_changed;
};

class TextFileWidget : public WidgetData {
public:

    TextFileWidget(core::BaseTDataContainer<core::TextFile> * p)
    : WidgetData(p)
    , m_data(p)
    , m_open(false){
//        m_buf.resize(500);
    }

    unsigned getMinimumHeight() override { return 45; }

    void internal_draw(float /*w*/, float /*h*/) override {
//        ImGui::PushItemWidth(w);
//        ImGui::PushID(this);

        m_buf.resize(m_data->getValue().getPath().size()+50);
        strncpy(m_buf.data(),m_data->getValue().getPath().c_str(),m_buf.size());
        if (ImGui::InputText(" ", m_buf.data(), m_buf.size(), ImGuiInputTextFlags_EnterReturnsTrue)) {
            m_data->beginEdit().setPath(m_buf.data());
            m_data->endEdit();
        }



        if(ImGui::Button("Open"))
        {
            const std::string open_dir = assist::core::helper::FileRepository::getParentDirectory(assist::core::helper::FileRepository::getScenePath());
            m_openFileDialog.SetPwd(open_dir.c_str());
            m_openFileDialog.SetTitle("Open file");
            if(!m_openFileDialog.IsOpened())
                m_openFileDialog.Open();
        }

        m_openFileDialog.Display();

        if(m_openFileDialog.HasSelected())
        {
            std::string temp = m_openFileDialog.GetSelected().string();
            m_openFileDialog.ClearSelected();
            m_openFileDialog.Close();

            m_data->beginEdit().setPath(temp.c_str());
            m_data->endEdit();
        }
        ImGui::SameLine();
        if(ImGui::Button("Edit")) {
            if (m_open) return;

            assist::core::helper::Scheduler::executeLater([=] {
                if (m_open) return;

                if (m_data->getValue().isLoaded()) {
                    m_open = true;
                    auto window_glfw = assist::visual::MainWindow::create<ImMainWindowEditor>(m_data->getValue().getPath().c_str(), false, 25,
                                                                                              m_data, &m_open);
                    if (window_glfw==NULL) std::cerr << "Cannot create external glfw window" << std::endl;
                }
            });
        }
        ImGui::SameLine();
        if(ImGui::Button("Reload")) {
            m_data->beginEdit().reload();
            m_data->endEdit();
        }

//        ImGui::PopID();
//        ImGui::PopItemWidth();

	}

private:
    std::vector<char> m_buf;
    core::BaseTDataContainer<core::TextFile> * m_data;
    ImGui::FileBrowser m_openFileDialog;
    bool m_open;

};

}
