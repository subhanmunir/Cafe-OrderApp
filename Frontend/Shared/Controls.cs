// Provides shared WPF colours, layout helpers, controls, and confirmation dialogs.

using System;
using System.Collections.Generic;
using System.ComponentModel;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Markup;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

public partial class CafeWindow
{
    static readonly Brush Green = Ink("#123E32"), Paper = Ink("#FAF7ED"), White = Ink("#FFFDF6"),
        Muted = Ink("#53665C"), Red = Ink("#A5371B"), Rule = Ink("#DADCCD"), Mint = Ink("#E4ECDD"),
        Gold = Ink("#FFCF75"), Clear = Brushes.Transparent;
    static Brush Ink(string hex) { return (Brush)new BrushConverter().ConvertFromString(hex); }
    static readonly FontFamily Serif = new FontFamily("Georgia");
    static readonly ControlTemplate ButtonShape = (ControlTemplate)XamlReader.Parse(
        @"<ControlTemplate xmlns='http://schemas.microsoft.com/winfx/2006/xaml/presentation' TargetType='Button'>
        <Border Name='box' Background='{TemplateBinding Background}' CornerRadius='5' Padding='{TemplateBinding Padding}'>
        <ContentPresenter HorizontalAlignment='{TemplateBinding HorizontalContentAlignment}' VerticalAlignment='Center'/>
        </Border><ControlTemplate.Triggers>
        <Trigger Property='IsMouseOver' Value='True'><Setter TargetName='box' Property='Opacity' Value='0.77'/></Trigger>
        <Trigger Property='IsPressed' Value='True'><Setter TargetName='box' Property='Opacity' Value='0.55'/></Trigger>
        <Trigger Property='IsEnabled' Value='False'><Setter TargetName='box' Property='Opacity' Value='0.45'/></Trigger>
        </ControlTemplate.Triggers></ControlTemplate>");

    static TextBlock Label(string text, double size = 15, Brush colour = null, bool bold = false)
    {
        return new TextBlock { Text = text, FontSize = size, Foreground = colour ?? Green,
            FontWeight = bold ? FontWeights.SemiBold : FontWeights.Normal,
            TextWrapping = TextWrapping.Wrap, VerticalAlignment = VerticalAlignment.Center };
    }
    static TextBlock Heading(string text, double size = 31, Brush colour = null)
    {
        var h = Label(text, size, colour);
        h.FontFamily = Serif;
        return h;
    }
    // Build buttons through one helper so event handlers display errors consistently.
    static Button Btn(string title, Action click, Brush bg = null, Brush fg = null, int height = 37)
    {
        var button = new Button { Content = title, FontSize = 14, FontWeight = FontWeights.SemiBold,
            Cursor = Cursors.Hand, Template = ButtonShape, Padding = new Thickness(11, 0, 11, 0),
            Height = height, Background = bg ?? Clear, Foreground = fg ?? Green };
        button.Click += delegate {
            try { click(); }
            catch (Exception e) { MessageBox.Show(e.Message, "Concordia 2", MessageBoxButton.OK, MessageBoxImage.Information); }
        };
        return button;
    }
    static T Add<T>(Panel parent, T child, double top = 0) where T : FrameworkElement
    {
        if (top != 0) child.Margin = new Thickness(0, top, 0, 0);
        parent.Children.Add(child);
        return child;
    }
    static T Pin<T>(DockPanel panel, T child, Dock side) where T : FrameworkElement
    {
        DockPanel.SetDock(child, side);
        return Add(panel, child);
    }
    static Border Pad(UIElement child, double x, double y, Brush bg = null)
    {
        return new Border { Padding = new Thickness(x,y,x,y), Background = bg, Child = child };
    }
    static ScrollViewer Scroll(UIElement child)
    {
        return new ScrollViewer { Content = child, VerticalScrollBarVisibility = ScrollBarVisibility.Auto,
            HorizontalScrollBarVisibility = ScrollBarVisibility.Disabled };
    }
    static void Line(Panel parent)
    {
        Add(parent, new Border { Height = 1, Background = Rule });
    }
    static DockPanel Row(UIElement left, FrameworkElement right)
    {
        var row = new DockPanel();
        Pin(row, right, Dock.Right);
        row.Children.Add(left);
        return row;
    }
    static TextBox Field()
    {
        return new TextBox { FontSize = 16, Padding = new Thickness(11,8,11,8), Background = White,
            BorderBrush = Ink("#A8B2A6"), Foreground = Green, VerticalContentAlignment = VerticalAlignment.Center };
    }
    static PasswordBox Secret()
    {
        return new PasswordBox { FontSize = 16, Padding = new Thickness(11,8,11,8),
            Background = White, BorderBrush = Ink("#A8B2A6"), Foreground = Green };
    }
    bool Confirm(string text, string title = "Please confirm", string action = "Confirm")
    {
        var dialog = new Window { Owner = this, Title = cafe, Width = 428, SizeToContent = SizeToContent.Height,
            WindowStartupLocation = WindowStartupLocation.CenterOwner, ResizeMode = ResizeMode.NoResize,
            ShowInTaskbar = false, Background = Paper };
        var panel = new StackPanel();
        dialog.Content = Pad(panel, 26, 24);
        Add(panel, Heading(title, 26));
        var details = Add(panel, Scroll(Label(text, 16)), 18);
        details.MaxHeight = Math.Min(300, ActualHeight / 2);
        var back = Btn("Go back", delegate { dialog.DialogResult = false; }, Mint, Green, 42);
        back.IsCancel = true;
        var accept = Btn(action, delegate { dialog.DialogResult = true; }, Green, White, 42);
        accept.Width = 175;
        Add(panel, Row(back, accept), 24);
        back.Margin = new Thickness(0, 0, 10, 0);
        return dialog.ShowDialog() == true;
    }
    static string Money(long n) { return "PKR " + n.ToString("N0"); }
    ImageBrush Photo() { return new ImageBrush(photo) { Stretch = Stretch.UniformToFill }; }

    StackPanel Sheet(string heading)
    {
        var panel = new StackPanel { MaxWidth = 680 };
        Add(content, Scroll(Pad(panel, 40, 34)));
        Add(panel, Heading(heading, 36));
        return panel;
    }
}
