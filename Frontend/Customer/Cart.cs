// Manages the customer's basket, payment confirmation, and reordering from saved receipts.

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
    DockPanel basket;

    long Total() { return dishes.Sum(d => (long)d.Price * d.Count); }
    // Use the latest known stock count for immediate feedback. Checkout checks stock again on the backend.
    void Adjust(Dish dish, int change)
    {
        if (change > 0 && dish.Count >= dish.Available)
            throw new Exception("Only " + dish.Available + " portions available for " + dish.Name + ".");
        dish.Count = Math.Max(0, checked(dish.Count + change));
        DrawBasket();
    }
    void ResetCart() { foreach (Dish d in dishes) d.Count = 0; }

    void DrawBasket()
    {
        basket.Children.Clear();
        long total = Total();
        var header = Row(Heading("Your order", 24), Btn("Clear", delegate {
            if (Total() > 0 && Confirm("Remove everything from your order?")) { ResetCart(); DrawBasket(); }
        }, Clear, Red));
        Pin(basket, header, Dock.Top);
        var footer = new StackPanel();
        Pin(basket, footer, Dock.Bottom);
        Line(footer);
        Add(footer, Row(Label("Total", 17, Green, true), Heading(Money(total), 22)), 14);
        if (total > balance)
            Add(footer, Label("Wallet balance too low. Reduce your order to continue.", 14, Red), 15);
        else
            Add(footer, Btn("Review & pay", Checkout, Green, White, 46), 15).IsEnabled = total > 0;
        var items = new StackPanel();
        Add(basket, Scroll(items));
        if (total == 0)
            Add(items, Label("Add a dish from the menu to start your order.", 15, Muted), 25);
        foreach (Dish item in dishes.Where(x => x.Count > 0))
        {
            Dish d = item;
            var remove = Btn("×", delegate { Adjust(d, -d.Count); }, Clear, Red, 28);
            remove.FontSize = 19;
            remove.ToolTip = "Remove " + d.Name;
            Add(items, Row(Label(d.Name, 15, Green, true), remove), 12);
            var step = new StackPanel { Orientation = Orientation.Horizontal };
            Add(step, Btn("−", delegate { Adjust(d, -1); }, Mint, Green, 30));
            Add(step, Pad(Label(d.Count.ToString()), 10, 0));
            Add(step, Btn("+", delegate { Adjust(d, 1); }, Mint, Green, 30));
            Add(items, Row(step, Label(Money((long)d.Count * d.Price), 14)), 8);
            Add(items, new Border { Height = 13 });
            Line(items);
        }
    }
    void Checkout()
    {
        string list = string.Join("\n", dishes.Where(d => d.Count > 0).Select(d => d.Count + " × " + d.Name));
        if (!Confirm(list + "\n\nPickup at " + cafe + "\nWallet after payment    " + Money(balance - Total()),
                     "Review your order", "Pay " + Money(Total()))) return;
        try {
            // Send one quantity per menu item in catalog order, including zero quantities.
            selectedOrder = Call("pay", string.Join(" ", dishes.Select(d => d.Count)));
        } catch {
            RefreshBalance();
            DrawBasket();
            throw;
        }
        ResetCart();
        notice = "Order confirmed";
        Navigate("Orders");
    }

    // Build a proposed cart update using current prices and availability before asking for confirmation.
    void Reorder(Receipt order)
    {
        ReadAvailability();
        var additions = new Dictionary<Dish,int>();
        var preview = new List<string>();
        foreach (var line in order.Items)
        {
            Dish dish = dishes.FirstOrDefault(x => x.Name == line[1]);
            int quantity = int.Parse(line[2]);
            if (dish == null || quantity <= 0 || dish.Available <= dish.Count) {
                preview.Add("Unavailable    " + line[3]);
                continue;
            }
            int previous;
            additions.TryGetValue(dish, out previous);
            long remaining = dish.Available - dish.Count - previous;
            if (quantity > remaining) {
                preview.Add("Skipped " + dish.Name + " (only " + remaining + " more available)");
                continue;
            }
            additions[dish] = checked(previous + quantity);
            preview.Add(quantity + " × " + dish.Name + "    " + Money((long)dish.Price * quantity));
        }
        if (additions.Count == 0) throw new Exception(string.Join("\n", preview));
        foreach (var pair in additions)
            if (pair.Value > int.MaxValue - pair.Key.Count) throw new Exception("Quantity too large.");
        long total = additions.Sum(pair => (long)pair.Key.Price * pair.Value);
        if (!Confirm(string.Join("\n", preview) + "\n\nAdd available items for " + Money(total) + " at current prices?")) return;
        foreach (var pair in additions) pair.Key.Count += pair.Value;
        Navigate("Menu");
    }
}
