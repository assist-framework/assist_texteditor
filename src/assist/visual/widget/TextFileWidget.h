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
#include <string>
#include <fstream>
#include <streambuf>

namespace assist::visual {


class ImMainWindowEditor : public BaseImExternalMainWindow {
public:

    ImMainWindowEditor(const char * name, core::BaseTDataContainer<core::TextFile> * d, const std::string & str, bool * o)
    : BaseImExternalMainWindow(name)
    , m_data(d)
    , m_open(o) {
        editor.SetText(str);
        editor.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
    }

    virtual ~ImMainWindowEditor() {
        *m_open = false;
    }

    virtual void internal_draw() {
        editor.Render("TextEditor");
    }

    bool internal_init() {
        return true;
    }

private:
    TextEditor editor;
    core::BaseTDataContainer<core::TextFile> * m_data;
    bool * m_open;
};

class TextFileWidget : public WidgetData {
public:

    TextFileWidget(core::BaseTDataContainer<core::TextFile> * p)
    : m_data(p)
    , m_open(false){
        m_buf.resize(500);
    }

    void draw(float, float) override
	{
//        int inputSize = std::max(500,(int) (m_data->getValue().p_filename.getValueString().size())*2);
//		if(!buf) delete buf;
//		buf = new char[inputSize];
//        strcpy(buf,m_data->getValue().p_filename.getValueString().c_str());



        ImGuiInputTextFlags input_text_flags = ImGuiInputTextFlags_EnterReturnsTrue;
        if (ImGui::InputText(" ", m_buf.data(), m_buf.size(), input_text_flags)) {
//            m_data->beginEdit().p_filename.setValueString(m_buf.data());
//            m_data->endEdit();
        }
        ImGui::SameLine();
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

//            m_data->beginEdit().p_filename.setValue(temp);
//            m_data->endEdit();

        }

        if(ImGui::Button("Edit")) {
            if (m_open) return;

//            std::cout << m_data->getValue() << std::endl;
//            for (auto it=m_data->getValue().getParams().cbegin();it!=m_data->getValue().getParams().cend();it++)
//                std::cout << "PATH = " << (*it)->getName() << " " << (*it)->getValueString() << std::endl;


//            if (m_data->getValue().getPath().empty()) {
//                std::cerr << "Error The path is empty" << std::endl;
//                return;
//            }


//                std::string filename = m_data->getValue().p_filename.getValue().getPath().c_str();
            std::string filename("/home/hadrien/test.flow");
            m_open = true;

            assist::core::helper::Scheduler::executeLater([=] {
                std::ifstream t("/home/hadrien/test.flow");
                std::stringstream buffer;
                buffer << t.rdbuf();


                auto window_glfw = assist::visual::MainWindow::create<ImMainWindowEditor>(filename.c_str(), false, 25, filename.c_str(), m_data, buffer.str(), &m_open);
                if (window_glfw==NULL) std::cerr << "Cannot create external glfw window" << std::endl;
            });
        }

	}

private:
    std::vector<char> m_buf;
    core::BaseTDataContainer<core::TextFile> * m_data;
    ImGui::FileBrowser m_openFileDialog;
    bool m_open;

};

}
