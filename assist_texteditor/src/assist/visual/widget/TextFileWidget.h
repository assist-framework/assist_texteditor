#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <map>
#include <set>
#include <memory>
#include <assist/visual/imgui.h>
#include <assist/core/type/TextFile.h>
#include <imfilebrowser.h>
#include <assist/visual/widget/WidgetFactory.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/visual/GuiTextEditor.h>

namespace assist::visual {
#if 0
class ImMainWindowEditor : public BaseCustomGUI {
public:

    ImMainWindowEditor(const char * filename, core::BaseTDataContainer<core::TextFile>::WPtr d, bool * o)
    : BaseCustomGUI(filename)
    , m_data(d)
    , m_open(o) {
        editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());

        auto data = m_data.lock();
        if (!data) return;
        reload_data(data.get());
    }

    virtual void internal_draw() {
        auto data = m_data.lock();
        if (!data) return;

        m_data_changed = data->getNbModification() == m_last_change;

        auto & io = ImGui::GetIO();
        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S)) {
            save_to_file(data.get());
            return;
        }
        if (m_text_changed && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_A)) {
            apply_to_data(data.get());
            return;
        }

        if (m_data_changed && io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_R)) {
            reload_data(data.get());
            return;
        }

        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::MenuItem("Save to file")) {
                save_to_file(data.get());
            }

            if (m_text_changed && ImGui::MenuItem("Apply to Data")) {
                apply_to_data(data.get());
            }

            if (m_data_changed && ImGui::MenuItem("Reload Data")) {
                reload_data(data.get());
            }

            ImGui::EndMainMenuBar();
        }

        ImGui::SetCursorPosY(20);
        editor.Render("TextEditor");

        if (editor.IsTextChanged()) {
            m_text_changed = true;
        }
    }

    void reload_data(core::BaseTDataContainer<core::TextFile> * d) {
        editor.SetText(d->getValue().getText());
        m_data_changed = false;
        m_text_changed = false;
        m_last_change = d->getNbModification();
    }

    void apply_to_data(core::BaseTDataContainer<core::TextFile> * d) {
        core::TextFile & data = d->beginEdit();
        data.setText(editor.GetText());
        d->endEdit();
        m_data_changed = false;
        m_text_changed = false;
        m_last_change = d->getNbModification();
    }

    void save_to_file(core::BaseTDataContainer<core::TextFile> * d) {
        std::ofstream file(d->getValue().getPath().c_str());
        if (file.is_open())
            file << editor.GetText();
        else
            std::cerr << "Cannot write in file " << d->getValue().getPath().c_str() << std::endl;
    }

    bool internal_init() {
        return true;
    }

private:
    TextEditor editor;
    core::BaseTDataContainer<core::TextFile>::WPtr m_data;
    bool * m_open;
    bool m_data_changed,m_text_changed;
    long m_last_change;
};
#endif

class TextFileWidget : public TBaseWidgetData<core::TextFile> {
public:

    TextFileWidget(core::ConnectableData<core::TextFile> * d)
    : TBaseWidgetData<core::TextFile>(d)
    , m_open(false){
//        m_buf.resize(500);
    }

    unsigned getMinimumHeight() override { return 45; }

    void draw(float /*w*/, float /*h*/) override {
        const core::TextFile * data = this->getValue();
        if (!data) return;

//        ImGui::PushItemWidth(w);
//        ImGui::PushID(this);

        m_buf.resize(data->getPath().size()+50);
        strncpy(m_buf.data(),data->getPath().c_str(),m_buf.size());
        if (ImGui::InputText(" ", m_buf.data(), m_buf.size(), ImGuiInputTextFlags_EnterReturnsTrue)) {
            if (auto d = this->beginEdit()) {
                d->setPath(m_buf.data());
                this->endEdit();
            }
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

            if (auto d = this->beginEdit()) {
                d->setPath(temp.c_str());
                this->endEdit();
            }
        }
        ImGui::SameLine();

#if 0
        if(ImGui::Button("Edit")) {
            if (m_open) return;

            assist::core::helper::Scheduler::executeLater([=] {
                if (m_open) return;

                if (data->getValue().isLoaded()) {
                    m_open = true;
                    auto window_glfw = assist::visual::MainWindow::create<ImMainWindowEditor>(data->getValue().getPath().c_str(), 25,
                                                                                              m_data, &m_open);
                    if (window_glfw==NULL) std::cerr << "Cannot create external glfw window" << std::endl;
                }
            });
        }
        ImGui::SameLine();
#endif

        if(ImGui::Button("Reload")) {
            if (auto d = this->beginEdit()) {
                d->reload();
                this->endEdit();
            }
        }

//        ImGui::PopID();
//        ImGui::PopItemWidth();
	}

private:
    std::vector<char> m_buf;
    ImGui::FileBrowser m_openFileDialog;
    bool m_open;

};

}
