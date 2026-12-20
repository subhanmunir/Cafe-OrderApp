// Shows the café directory and highlights dishes from ratings and the customer's order history.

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
    // Only the active café opens a menu. Upcoming cafés are displayed as informational cards.
    void CustomerCafes(string[] upcoming)
    {
        Title = "NUST Cafés   /   Customer";
        var shell = new DockPanel { Background = Paper };
        var signOut = Btn("Sign out", delegate {
            Call("logout");
            identity = "";
            ShowEntry();
        }, Mint, Green);
        Pin(shell, Pad(Row(Heading("NUST Cafés", 26, Paper), signOut), 32, 12, Green), Dock.Top);

        var body = new StackPanel { MaxWidth = 1080 };
        Add(shell, Scroll(Pad(body, 32, 24)));
        Add(body, Heading("Choose a café", 39));
        Add(body, Label("H-12 campus, Islamabad  ·  Pickup", 15, Muted), 5);

        var feature = Add(body, new Grid { Background = White, MinHeight = 168 }, 18);
        feature.ColumnDefinitions.Add(new ColumnDefinition());
        feature.ColumnDefinitions.Add(new ColumnDefinition());
        Add(feature, new Border { Background = Photo() });
        var details = new StackPanel { VerticalAlignment = VerticalAlignment.Center };
        Grid.SetColumn(Add(feature, Pad(details, 22, 18)), 1);
        Add(details, Heading(cafe, 29));
        Add(details, Label("Open for pickup", 15, Muted), 5);
        var menu = Add(details, Btn(cafe + "   ·   View menu →", delegate { Navigate("Menu"); },
            Green, White, 42), 14);
        menu.HorizontalAlignment = HorizontalAlignment.Left;
        menu.IsDefault = true;

        AddTopItems(body);
        AddFrequentlyOrdered(body);
        Add(body, Heading("More campus cafés", 25), 24);
        var cards = Add(body, new System.Windows.Controls.Primitives.UniformGrid { Columns = 3 }, 10);
        foreach (var name in upcoming)
        {
            var card = new StackPanel();
            Add(card, Label(name, 16, Green, true));
            Add(card, Label("Coming soon", 13, Muted), 4);
            var tile = Add(cards, Pad(card, 14, 12, Mint));
            tile.Margin = new Thickness(0, 0, 8, 8);
        }
        Content = shell;
    }
    void AddTopItems(StackPanel body)
    {
        var picks = new StackPanel();
        Add(picks, Heading("Top items at " + cafe, 24));
        try {
            ReadItemRatings();
            var ranked = RankedDishes().ToList();
            if (ranked.Count == 0)
                Add(picks, Label("Dishes appear here after customers rate their collected orders.", 14, Muted), 6);
            foreach (var dish in ranked) {
                var line = new DockPanel();
                Pin(line, new Image { Source = DishPhoto(dish), Width = 44, Height = 44,
                    Margin = new Thickness(0, 0, 10, 0) }, Dock.Left);
                Pin(line, Label(itemRatings[dish.Name].Average.ToString("0.0") + " ★", 14, Red, true), Dock.Right);
                Add(line, Label(dish.Name, 14, Green, true));
                Add(picks, line, 8);
            }
        } catch (InvalidOperationException) {
            Add(picks, Label("Ratings are temporarily unavailable.", 14, Muted), 6);
        }
        Add(body, Pad(picks, 16, 14, White), 18);
    }
}
