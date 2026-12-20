// Lets staff change preparation times, daily portion limits, and sales status for their counter.

using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;

public partial class CafeWindow
{
    readonly Dictionary<int, TextBlock> soldLabels = new Dictionary<int, TextBlock>();
    readonly Dictionary<int, Button> salesButtons = new Dictionary<int, Button>();
    StackPanel queueList, settingList;
    TextBox filter;

    void Decide(Dish dish, string choice)
    {
        Call("decision", dish.Id.ToString(), choice);
        RefreshKitchen();
    }

    static string SoldText(string[] plan)
    {
        return plan[4] + "  /  " + (plan[6] == "1" ? "Stopped" : plan[1]);
    }

    void DrawSettings()
    {
        if (limits == null) return;
        settingList.Children.Clear();
        soldLabels.Clear();
        salesButtons.Clear();
        foreach (Dish item in dishes.Where(d => d.Counter == selectedCounter)) {
            Dish dish = item;
            if (dish.Name.IndexOf(filter.Text.Trim(), StringComparison.OrdinalIgnoreCase) < 0) continue;
            // Dish IDs start at one. The plan rows use the same catalog order with zero-based indexing.
            var plan = limits[dish.Id-1];
            var limit = Field();
            var minutes = Field();
            limit.Text = plan[3];
            minutes.Text = plan[2];
            var row = new DockPanel();
            var sales = Pin(row, Btn(plan[6] == "1" ? "Resume sales" : "Pause sales", delegate {
                Decide(dish, limits[dish.Id-1][6] == "1" ? "resume" : "stop");
            }, White, Green), Dock.Right);
            sales.Width = 105;
            salesButtons[dish.Id] = sales;
            var save = Pin(row, Btn("Save", delegate {
                Call("configure", dish.Id.ToString(), limit.Text.Trim(), minutes.Text.Trim());
                RefreshKitchen();
                limit.Text = limits[dish.Id-1][3];
                minutes.Text = limits[dish.Id-1][2];
                kitchenError.Text = "Saved settings for " + dish.Name + ".";
            }, Mint), Dock.Right);
            save.Width = 72;
            Pin(row, Pad(minutes, 7, 0), Dock.Right).Width = 110;
            Pin(row, Pad(limit, 7, 0), Dock.Right).Width = 110;
            var sold = Pin(row, Label(SoldText(plan), 14, Muted), Dock.Right);
            sold.Width = 146;
            soldLabels[dish.Id] = sold;
            Add(row, Label(dish.Name, 15, Green, true));
            Add(settingList, Pad(row, 0, 7));
            Line(settingList);
        }
        if (settingList.Children.Count == 0) Add(settingList, Label("No matching dishes."));
    }
}
