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


class ImMainWindowEditor : public visual::MainWindow {
public:

    ImMainWindowEditor(const char * name, core::DataNode<core::TextFile> * d, bool & o)
    : visual::MainWindow(name)
    , m_data(d)
    , m_open(o) {}

    virtual ~ImMainWindowEditor() { m_open = false; }

    virtual void draw() {

    }

    void mouse_button_callback(int button, int action, int mods) override {
        ImGui::SetCurrentContext(m_imguicontext);
        ImGui_ImplGlfw_MouseButtonCallback(m_window,button,action,mods);
    }

    void cursor_position_callback(double xpos, double ypos) override {
        ImGui::SetCurrentContext(m_imguicontext);
        ImGui_ImplGlfw_CursorPosCallback(m_window,xpos,ypos);
    }

    void scroll_callback(double xoffset, double yoffset) override {
        ImGui::SetCurrentContext(m_imguicontext);
        ImGui_ImplGlfw_ScrollCallback(m_window,xoffset,yoffset);
    }

    void cursor_enter_callback(int entered) override {
        ImGui::SetCurrentContext(m_imguicontext);
        ImGui_ImplGlfw_CursorEnterCallback(m_window,entered);
    }

    void key_callback(int key, int scancode, int action, int mods) override {
        ImGui::SetCurrentContext(m_imguicontext);
        ImGui_ImplGlfw_KeyCallback(m_window,key,scancode,action,mods);
    }

    void character_callback(unsigned int codepoint) override {
        ImGui::SetCurrentContext(m_imguicontext);
        ImGui_ImplGlfw_CharCallback(m_window,codepoint);
    }

private:
    ImGuiContext* m_imguicontext;
    GuiTextEditor m_editor;
    core::DataNode<core::TextFile> * m_data;
    bool & m_open;
};

class TextFileWidget : public WidgetData {
public:

    TextFileWidget(core::BaseTDataContainer<core::TextFile> * p)
    : m_data(p)
    , m_open(false){
//        m_buf.resize(500);
    }

    void draw(float, float) override
	{
//        int inputSize = std::max(500,(int) (m_data->getValue().p_filename.getValueString().size())*2);
//		if(!buf) delete buf;
//		buf = new char[inputSize];
//        strcpy(buf,m_data->getValue().p_filename.getValueString().c_str());



//		ImGuiInputTextFlags input_text_flags = ImGuiInputTextFlags_EnterReturnsTrue;
//        if (ImGui::InputText(" ", m_buf.data(), m_buf.size(), input_text_flags)) {
//            m_data->beginEdit().p_filename.setValueString(m_buf.data());
//            m_data->endEdit();
//		}
//		ImGui::SameLine();
//		if(ImGui::Button("Open"))
//		{
//            const std::string open_dir = assist::core::helper::FileRepository::getParentDirectory(assist::core::helper::FileRepository::getScenePath());
//            m_openFileDialog.SetPwd(open_dir.c_str());
//			m_openFileDialog.SetTitle("Open file");
//			if(!m_openFileDialog.IsOpened())
//				m_openFileDialog.Open();


//		}

//		m_openFileDialog.Display();

//		if(m_openFileDialog.HasSelected())
//		{
//			std::string temp = m_openFileDialog.GetSelected().string();
//			m_openFileDialog.ClearSelected();
//			m_openFileDialog.Close();

//            m_data->beginEdit().p_filename.setValue(temp);
//            m_data->endEdit();

//		}

        if(ImGui::Button("Open")) {

            std::cout << m_data->getValue().p_filename.getValue() << std::endl;
//            for (auto it=m_data->getValue().getParams().cbegin();it!=m_data->getValue().getParams().cend();it++)
//                std::cout << "PATH = " << (*it)->getName() << " " << (*it)->getValueString() << std::endl;


//            if (m_data->getValue().getPath().empty()) {
//                std::cerr << "Error The path is empty" << std::endl;
//                return;
//            }

//            if (!m_open) {
//                assist::core::helper::Scheduler::executeLater([=] {
//                    auto window_glfw = assist::visual::MainWindow::create<ImMainWindowEditor>(m_data->getValue().p_filename.getValue().getPath().c_str(), false, 25, m_data, m_open);
//                    if (window_glfw==NULL) std::cerr << "Cannot create external glfw window" << std::endl;
//                });
//            }
        }

	}

private:
//    std::vector<char> m_buf;
    core::BaseTDataContainer<core::TextFile> * m_data;
//	ImGui::FileBrowser m_openFileDialog;
    bool m_open;

};

}
