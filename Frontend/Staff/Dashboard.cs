// Creates staff pages and updates them from the kitchen board returned by the backend.

using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;

public partial class CafeWindow
{
    string kitchenPage, lastBoard, lastWarning;
    TextBlock kitchenError, warningText;
    Border warning;
    Border newOrders;
    TextBlock pendingText;

    List<string[]> limits, queue;

    void StaffPage(string target)
    {
        kitchenPage = target;
        lastBoard = null;
        limits = null;
        lastWarning = null;
        soldLabels.Clear();
        salesButtons.Clear();
        warningText = Label("", 15, White, true);
        var review = Btn("Review limits", delegate { Navigate("Queue"); }, Paper, Red);
        warning = Pin(content, Pad(Row(warningText, review), 24, 9, Red), Dock.Top);
        warning.Visibility = Visibility.Collapsed;
        pendingText = Label("", 15, Green, true);
        newOrders = Pin(content, Pad(Row(pendingText, Btn("Open queue", delegate { Navigate("Queue"); },
            Green, White)), 24, 8, Mint), Dock.Top);
        newOrders.Visibility = Visibility.Collapsed;
        kitchenError = Pin(content, Label("", 14, Red), Dock.Bottom);
        if (target == "Account") AccountPage();
        if (target == "Queue") {
            var header = new StackPanel();
            Pin(content, Pad(header, 30, 18), Dock.Top);
            Add(header, Heading("Order queue", 32));
            Add(header, Label("Choose a pickup time to start preparation. Orders update automatically.", 15, Muted), 5);
            queueList = new StackPanel();
            queueScroll = Add(content, Scroll(Pad(queueList, 30, 0)));
        }
        if (target == "Item settings") {
            var header = new StackPanel();
            Pin(content, Pad(header, 30, 16), Dock.Top);
            Add(header, Heading("Item settings", 32));
            Add(header, Label("Daily portions reset at midnight. Preparation times apply to new orders.", 15, Muted), 5);
            filter = Field();
            Add(header, Row(Pad(Label("Find a dish", 15, Muted), 0, 10), filter), 14);
            filter.Width = 280;
            filter.TextChanged += delegate { DrawSettings(); };
            var columns = Add(header, new DockPanel(), 16);
            Pin(columns, Label("Sales", 13, Muted), Dock.Right).Width = 105;
            Pin(columns, Label("Save", 13, Muted), Dock.Right).Width = 90;
            Pin(columns, Label("Prep (min)", 13, Muted), Dock.Right).Width = 110;
            Pin(columns, Label("Daily limit", 13, Muted), Dock.Right).Width = 110;
            Pin(columns, Label("Sold / Available", 13, Muted), Dock.Right).Width = 146;
            Add(columns, Label("Menu item", 13, Muted));
            settingList = new StackPanel();
            Add(content, Scroll(Pad(settingList, 30, 0)));
        }
        StartKitchenTimer(target);
        RefreshKitchen();
    }

    void RefreshKitchen()
    {
        string snapshot = Call("board");
        kitchenError.Text = "";
        if (snapshot == lastBoard) return;
        bool first = lastBoard == null;
        lastBoard = snapshot;
        var rows = snapshot.Split('\n').Select(line => line.Split('\t')).ToList();
        // D rows contain dish availability and settings. Q rows contain orders for the selected counter.
        limits = rows.Where(row => row[0] == "D").ToList();
        queue = rows.Where(row => row[0] == "Q").ToList();
        int pending = queue.Count(row => row[3] == "Pending");
        pendingText.Text = pending == 1 ? "1 order needs a pickup time" : pending + " orders need pickup times";
        newOrders.Visibility = kitchenPage != "Queue" && pending > 0 ? Visibility.Visible : Visibility.Collapsed;
        var blocked = dishes.Where(d => d.Counter == selectedCounter && limits[d.Id-1][1] == "0" && limits[d.Id-1][6] == "0").ToList();
        warning.Visibility = blocked.Count == 0 ? Visibility.Collapsed : Visibility.Visible;
        string message = string.Join(", ", blocked.Select(d => d.Name));
        if (message != "" && message != lastWarning) {
            warningText.Text = "Daily limit reached: " + string.Join(", ", blocked.Take(2).Select(d => d.Name))
                + (blocked.Count > 2 ? " and " + (blocked.Count - 2) + " more" : "") + ". Sales paused.";
            System.Media.SystemSounds.Exclamation.Play();
        }
        lastWarning = message;
        if (kitchenPage == "Queue") DrawQueue();
        if (kitchenPage == "Item settings" && first) DrawSettings();
        // Refresh counts and sales buttons in place so polling preserves unsaved edits.
        foreach (var entry in soldLabels)
            entry.Value.Text = SoldText(limits[entry.Key - 1]);
        foreach (var entry in salesButtons)
            entry.Value.Content = limits[entry.Key - 1][6] == "1" ? "Resume sales" : "Pause sales";
    }
}
