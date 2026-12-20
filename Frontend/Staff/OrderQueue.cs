// Shows low-stock decisions and order actions for the signed-in counter.

using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;

public partial class CafeWindow
{
    ScrollViewer queueScroll;

    void DrawQueue()
    {
        // Preserve the staff member's scroll position when polling refreshes the queue.
        double offset = queueScroll.VerticalOffset;
        queueList.Children.Clear();
        foreach (Dish item in dishes.Where(d => d.Counter == selectedCounter && limits[d.Id-1][1] == "0")) {
            Dish dish = item;
            string[] record = limits[dish.Id-1];
            var actions = new WrapPanel();
            if (record[6] == "1") {
                Add(actions, Btn("Resume sales", delegate { Decide(dish,"resume"); }, Green, White));
            } else {
                Add(actions, Btn("Allow 10 more", delegate { Decide(dish,"more"); }, Green, White));
                Add(actions, Btn("Stop for today", delegate { Decide(dish,"stop"); }, White, Red));
            }
            var line = Label(dish.Name + "    /    " + record[4] + " sold today" +
                (record[6] == "1" ? "    /    Stopped" : "    /    Limit reached"), 15, Red, true);
            Add(queueList, Pad(Row(line, actions), 14, 10, White), 6);
        }
        foreach (string stageName in new[] { "Pending", "Preparing", "Ready for pickup" }) {
            var group = queue.Where(row => row[3] == stageName).ToList();
            Add(queueList, Heading(stageName + "   ·   " + group.Count, 23), 18);
            foreach (var entry in group) {
                var row = entry;
                var body = new StackPanel();
                Add(body, Label("#" + row[1] + "    /    " + row[2], 13, Muted));
                Add(body, Label(row[5], 17, Green, true), 5);
                Add(body, Label(row[4], 14, Red), 5);
                var buttons = new StackPanel { Orientation = Orientation.Horizontal, VerticalAlignment = VerticalAlignment.Center };
                if (stageName == "Pending") {
                    foreach (string extra in new[] { "0", "5", "10" }) {
                        string value = extra;
                        var button = Add(buttons, Btn(value == "0" ? "On time" : "+" + value + " min", delegate {
                            Call("advance", row[1], value);
                            RefreshKitchen();
                        }, value == "0" ? Green : Mint, value == "0" ? White : Green));
                        button.Margin = new Thickness(5,0,0,0);
                    }
                } else if (stageName == "Preparing") {
                    Add(buttons, Btn("Mark ready", delegate {
                        Call("advance", row[1], "ready");
                        RefreshKitchen();
                    }, Green, White));
                // Offer handover only after every counter has marked its part of the order ready.
                } else if (row[6] == "1") {
                    Add(buttons, Btn("Confirm pickup", delegate {
                        if (!Confirm("Check the customer’s receipt for order #" + row[1] +
                            " before handing over this counter’s items.", "Confirm pickup", "Handed over")) return;
                        Call("advance", row[1], "pickup");
                        RefreshKitchen();
                    }, Green, White));
                }
                Add(queueList, Pad(Row(body, buttons), 16, 13, White), 9);
            }
        }
        Add(queueList, new Border { Height = 24 });
        queueScroll.ScrollToVerticalOffset(offset);
    }
}
