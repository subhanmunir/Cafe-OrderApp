// Switches between signed-out screens and the customer or staff pages in the main window.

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
    StackPanel EntryForm(bool choosing)
    {
        Title = (choosing ? "NUST Cafés" : cafe) + (staff ? "   /   Staff" : "   /   Customer");
        // Pause polling while displaying an entry form.
        timer.Stop();
        kitchenTimer.Stop();
        var grid = new Grid { Background = Paper };
        grid.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(1.06, GridUnitType.Star) });
        grid.ColumnDefinitions.Add(new ColumnDefinition());
        var cover = Add(grid, new Grid { Background = Photo() });
        var mark = Heading(choosing ? "N" : "C2", 36, Paper);
        mark.FontStyle = FontStyles.Italic;
        mark.HorizontalAlignment = HorizontalAlignment.Center;
        Add(cover, new Border { Background = Green, BorderBrush = Paper, BorderThickness = new Thickness(2),
            Width = 86, Height = 86, CornerRadius = new CornerRadius(43), Child = mark,
            VerticalAlignment = VerticalAlignment.Top, HorizontalAlignment = HorizontalAlignment.Left,
            Margin = new Thickness(32) });
        var form = new StackPanel { Width = 348, VerticalAlignment = VerticalAlignment.Center };
        var side = Add(grid, Scroll(Pad(form, 20, 28)));
        Grid.SetColumn(side, 1);
        side.VerticalContentAlignment = VerticalAlignment.Center;
        Add(form, Label(staff ? "NUST     /     KITCHEN" : "NUST     /     CAMPUS CAFÉ", 12, Red, true));
        Content = grid;
        return form;
    }

    // Clear pickup notifications before returning to the entry screen.
    void ShowEntry()
    {
        alertedOrders.Clear();
        readyOrder = null;
        keepAlertsRunning = false;
        if (readyIcon != null) readyIcon.Visible = false;
        if (staff) ChooseCafe(); else Login();
    }

    void ChooseCafe()
    {
        string[] upcoming = {
            "Concordia 1", "C3 Café", "C4 Café", "S3H Café", "NICE Café",
            "Coffee Lounge", "Inno Café", "Retro Café", "South Edge Café",
            "Coffee Tea & Ice", "Refreshment Corner"
        };
        if (!staff) {
            CustomerCafes(upcoming);
            return;
        }
        var form = EntryForm(true);
        Add(form, Heading("Choose a café", 42), 6);
        Add(form, Label("H-12 campus, Islamabad", 15, Muted), 4);
        var active = Add(form, Btn(cafe + "   →", ChooseCounter, Green, White, 48), 20);
        active.FontSize = 17;
        active.IsDefault = true;
        foreach (var name in upcoming)
        {
            Add(form, Pad(Row(Label(name, 15, Green, true), Label("Coming soon", 13, Muted)), 10, 9));
            Line(form);
        }
    }

    // Rebuild the page and route to the staff or customer view for the current role.
    void Navigate(string target)
    {
        customerPage = target;
        kitchenTimer.Stop();
        var shell = new DockPanel { Background = Paper };
        var nav = new DockPanel { LastChildFill = false };
        Pin(shell, Pad(nav, 23, 14, Green), Dock.Top);
        var wordmark = Heading(cafe, 25, Paper);
        wordmark.FontStyle = FontStyles.Italic;
        Pin(nav, Pad(wordmark, 10, 0), Dock.Left);
        var pages = staff ? new[] { "Queue", "Item settings", "Account" } : new[] { "Menu", "Orders", "Account" };
        foreach (var name in pages)
        {
            string dest = name;
            Pin(nav, Btn(name, delegate { Navigate(dest); }, Clear, target == name ? Gold : Paper), Dock.Left);
        }
        content = Add(shell, new DockPanel());
        Content = shell;
        if (staff) {
            Pin(nav, Pad(Label("COUNTER " + selectedCounter, 13, Gold, true), 12, 9), Dock.Right);
            StaffPage(target);
            return;
        }
        readyMessage = Label("", 15, Green, true);
        readyBanner = Pin(content, Pad(Row(readyMessage, Btn("View order", OpenReadyOrder, Green, White)),
            24, 8, Mint), Dock.Top);
        readyBanner.Visibility = Visibility.Collapsed;
        walletButton = Pin(nav, Btn("Wallet", delegate { Navigate("Wallet"); }, Mint), Dock.Right);
        var wallet = RefreshBalance();
        if (target == "Menu") MenuPage();
        if (target == "Wallet") WalletPage(wallet);
        if (target == "Account") AccountPage();
        if (target == "Orders") OrdersPage();
        timer.Start();
    }
}
