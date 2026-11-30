#pragma once

#include "MainWindow.g.h"
#include "Soft.h"
#include "pch.h"

namespace winrt::MuckSoftUI::implementation
{
    struct MainWindow : MainWindowT<MainWindow>
    {
        MainWindow()
        {
            ExtendsContentIntoTitleBar(true);
            SetTitleBar(AppTitleBar());
            ResizeWindow();
        }

        int32_t MyProperty();
        void MyProperty(int32_t value);
        void ResizeWindow();
        void Next(winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void Restart(winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void foundMuck();
        void OpenCheatPanel();
        void OpenOpenCheatPanel(winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
        void SetValue(winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::Controls::INumberBoxValueChangedEventArgs const& e);
        void OnApplyClick(winrt::Windows::Foundation::IInspectable const& sender,
            winrt::Microsoft::UI::Xaml::RoutedEventArgs const& e);
    };
}

namespace winrt::MuckSoftUI::factory_implementation
{
    struct MainWindow : MainWindowT<MainWindow, implementation::MainWindow>
    {
    };
}
