// Displays saved receipts, pickup progress, and customer actions for each stage of an order.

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
    class Receipt
    {
        public string[] Info;
        public List<string[]> Items = new List<string[]>();
    }
    // The backend sends one O row per order followed by its I rows for individual dishes.
    List<Receipt> Receipts()
    {
        var result = new List<Receipt>();
        foreach (string line in Call("orders").Split('\n'))
        {
            var parts = line.Split('\t');
            if (parts[0] == "O") result.Add(new Receipt { Info = parts });
            if (parts[0] == "I") result.Last().Items.Add(parts);
        }
        return result;
    }
    TextBlock progress;
    string stage;

    // Track statuses and ratings so polling can rebuild the page when the available actions change.
    static string OrderStatuses(List<Receipt> orders)
    {
        return string.Join("\n", orders.Select(order => order.Info[1] + "\t" + order.Info[4] +
            string.Concat(order.Items.Select(item => "\t" + item[4] + "/" + item[5]))));
    }

    void AddPickupTracker(StackPanel sheet, string status)
    {
        if (status == "Cancelled") return;
        string[] steps = { "Order placed", "Preparing", "Ready for pickup", "Collected" };
        int current = status == "Collected" ? 3 : IsReady(status) ? 2 : status == "Preparing" ? 1 : 0;
        var tracker = Add(sheet, new System.Windows.Controls.Primitives.UniformGrid { Rows = 1 }, 16);
        for (int i = 0; i < steps.Length; i++)
        {
            var step = Label((i < current ? "✓  " : "") + steps[i], 13, i == current ? White : Muted, i == current);
            step.TextAlignment = TextAlignment.Center;
            var tile = Add(tracker, Pad(step, 6, 8, i == current ? Green : Mint));
            tile.Margin = new Thickness(0, 0, 4, 0);
            if (i == current) System.Windows.Automation.AutomationProperties.SetName(step, "Current step, " + steps[i]);
        }
    }
    void OrdersPage()
    {
        var orders = Receipts();
        displayedOrderStatuses = OrderStatuses(orders);
        progress = null;
        if (orders.Count == 0) {
            Add(Sheet("My orders"), Label("Your first order will appear here.", 16, Muted), 20);
            return;
        }
        var current = orders.FirstOrDefault(o => o.Info[1] == selectedOrder) ?? orders.First();
        var data = current.Info;
        selectedOrder = data[1];
        stage = data[4];
        var rail = new StackPanel();
        var history = Pin(content, Scroll(Pad(rail, 16, 22, Mint)), Dock.Left);
        history.Width = 282;
        Add(rail, Heading("My orders", 26));
        foreach (var entry in orders)
        {
            var f = entry.Info;
            var card = new StackPanel();
            Add(card, Label(f[3], 13, Muted));
            Add(card, Label(f[2] + "    " + Money(long.Parse(f[6])), 15, Green, true), 4);
            Add(card, Label(f[4], 14, Red), 4);
            var pick = Add(rail, Btn("", delegate { selectedOrder = f[1]; Navigate("Orders"); },
                    selectedOrder == f[1] ? White : Clear, Green, 92), 8);
            pick.Content = card;
            pick.HorizontalContentAlignment = HorizontalAlignment.Left;
        }
        var sheet = Sheet(notice.Length > 0 ? notice : data[2]);
        notice = "";
        Add(sheet, Label("#" + data[1] + "    /    " + data[3], 14, Muted), 8);
        AddPickupTracker(sheet, stage);
        progress = Add(sheet, Label(data[5], 21, Red, true), 18);
        var actionRow = Add(sheet, new WrapPanel(), 14);
        if (stage == "Pending")
            Add(actionRow, Btn("Cancel order", delegate {
                if (Confirm("Cancel this order?" + (data[7] == "Paid (demo wallet)" ? "\nThe payment will be refunded to your wallet." : ""))) {
                    Call("cancel", data[1]); Navigate("Orders");
                }
            }, Mint, Red));
        if (IsReady(stage) && data.Length > 8 && data[8] == "staff")
            Add(sheet, Label("Show this order number at each counter listed below. Staff will confirm your pickup.", 14, Muted), 12);
        else if (IsReady(stage))
            Add(actionRow, Btn("Confirm pickup", delegate {
                if (Confirm("Have you picked up your food?")) { Call("collect", data[1]); Navigate("Orders"); }
            }, Green, White));
        Add(actionRow, Btn("Refresh", delegate { Navigate("Orders"); }));
        Add(sheet, new Border { Height = 15 });
        Line(sheet);
        int index = 0;
        foreach (string[] item in current.Items)
        {
            int number = ++index;
            string estimate = item.Length > 5 && item[5] != "" && stage != "Cancelled" ? "    /    " + item[5] + " min" : "";
            var dish = dishes.FirstOrDefault(d => d.Name == item[1]);
            string counter = data.Length > 8 && data[8] == "staff" && dish != null ? "    /    Counter " + dish.Counter : "";
            Add(sheet, Label(item[3] + estimate + counter, 16, Green, true), 14);
            if (stage == "Collected" && item[4] == "0")
            {
                var ratings = Add(sheet, new WrapPanel(), 6);
                Add(ratings, Label("Rate this dish   ", 14, Muted));
                for (int s = 1; s <= 5; s++)
                {
                    int score = s;
                    Add(ratings, Btn(s + " ★", delegate {
                        if (Confirm("Save a rating of " + score + "/5 for " + item[1] + "?")) {
                            Call("rate", data[1], number.ToString(), score.ToString()); Navigate("Orders");
                        }
                    }, Mint));
                }
            }
            else if (item[4] != "0") Add(sheet, Label("Your rating   " + item[4] + " / 5", 14, Muted), 4);
        }
        Add(sheet, Heading("Total    " + Money(long.Parse(data[6])), 22), 24);
        string payment = data[7] == "Paid (demo wallet)" ? "Paid from wallet"
            : data[7] == "Refunded (demo wallet)" ? "Refunded to wallet" : data[7];
        Add(sheet, Label(payment, 14, Muted), 7);
        Add(sheet, Btn("Order again", delegate { Reorder(current); }, Green, White, 43), 20);
    }
}
