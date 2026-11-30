#include "pch.h"
#include <future>
#include "Soft.h"
#include "MainWindow.xaml.h"
#include <winrt/Microsoft.UI.Windowing.h>
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif

using namespace winrt;
using namespace Microsoft::UI::Xaml;

namespace winrt::MuckSoftUI::implementation
{
    int32_t MainWindow::MyProperty()
    {
        throw hresult_not_implemented();
    }

    void MainWindow::MyProperty(int32_t /* value */)
    {
        throw hresult_not_implemented();
    }

    void MainWindow::ResizeWindow() {
        winrt::Microsoft::UI::Windowing::AppWindow appWindow = this->AppWindow();
        appWindow.Resize({ 600, 400 });
    }

    void MainWindow::Next(winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e) {

        if (pid == NULL) {
            nbox1().Header(box_value(L"Muck not found"));
            return;
        }

        if (adress != NULL) {
            OpenCheatPanel();
            return;
        }

        nextbtn().IsEnabled(false);
        uvalue = nbox1().Value();
        
        std::future<void> callibr = std::async(std::launch::async, calibration);
        while (true) {
            if (callibr.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
                callibr.get();
                nbox1().Header(box_value(candidates.size()));
                break;
            }     
        }
        nextbtn().IsEnabled(true);
    }

    void MainWindow::Restart(winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e) {

        pid = GetProcessIDbyName(L"Muck.exe");

        if (pid == NULL) {
            nbox1().Header(box_value(L"Muck not found"));
            return;
        }

        nbox1().Value(NULL);
        candidates.clear();
        stage = 1;
        nbox1().Header(box_value(0));
    }

    void MainWindow::foundMuck() {
        if (pid) {
            nbox1().Header(box_value(0));
        }
        else {
            nbox1().Header(box_value(L"Muck not found"));
        }
    }

    void MainWindow::OpenCheatPanel() {

        MainPanel().Visibility(Visibility::Collapsed);
        nbox1().Visibility(Visibility::Collapsed);

        CheatPanel().Visibility(Visibility::Visible);
    }

    void MainWindow::OpenOpenCheatPanel(winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e) {

        OpenCheatPanel();
    }

    void MainWindow::SetValue(winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Microsoft::UI::Xaml::Controls::INumberBoxValueChangedEventArgs const& e) {

        if (pid == 0) return;
        NewValue = valuebox().Value();
        auto a = parameters().SelectedItem().as<winrt::Microsoft::UI::Xaml::Controls::ComboBoxItem>();
        hstring text = a.Content().as<winrt::hstring>();
        changeMemory(winrt::to_string(text));
        
        controlmaxhp();
    }

    void MainWindow::OnApplyClick(winrt::Windows::Foundation::IInspectable const& sender,
        winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e) {

        if (pid == 0) return;
        NewValue = valuebox().Value();
        auto a = parameters().SelectedItem().as<winrt::Microsoft::UI::Xaml::Controls::ComboBoxItem>();
        hstring text = a.Content().as<winrt::hstring>();
        changeMemory(winrt::to_string(text));

        controlmaxhp();
    }
}
