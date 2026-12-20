// Builds the menu browser with category filters, search, favourites, and the basket.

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
    HashSet<string> stars = new HashSet<string>();

    StackPanel dishList;
    ScrollViewer dishScroll;
    TextBox query;

    // Reload saved favourites and current stock when entering the menu.
    void MenuPage()
    {
        ReadAvailability();
        stars = new HashSet<string>(Call("favourites").Split('\n'));
        try {
            ReadItemRatings();
        } catch (InvalidOperationException) {
            itemRatings.Clear();
        }
        var categories = new StackPanel();
        var rail = Pin(content, Scroll(Pad(categories, 12, 20)), Dock.Left);
        rail.Background = Mint;
        rail.Width = 158;
        Add(categories, Pad(Label("BROWSE", 12, Muted, true), 10, 8));
        foreach (string group in new[] { "All items", "Favourites" }.Concat(dishes.Select(d => d.Category).Distinct()))
        {
            string target = group;
            var pick = Add(categories, Btn(group, delegate { category = target; Navigate("Menu"); },
                category == group ? Green : Clear, category == group ? Paper : Green, 34));
            pick.HorizontalContentAlignment = HorizontalAlignment.Left;
            if (category == group) pick.Loaded += delegate { pick.BringIntoView(); };
        }
        basket = new DockPanel();
        var ticket = Pin(content, Pad(basket, 20, 22, White), Dock.Right);
        ticket.Width = 300;
        ticket.BorderBrush = Rule;
        ticket.BorderThickness = new Thickness(1,0,0,0);
        var center = new DockPanel();
        Add(content, Pad(center, 22, 20));
        var title = new DockPanel();
        Pin(center, title, Dock.Top);
        var crop = new Border { Background = Photo(), Width = 118, Height = 82, CornerRadius = new CornerRadius(6) };
        Pin(title, crop, Dock.Right);
        var copy = Add(title, new StackPanel { VerticalAlignment = VerticalAlignment.Center });
        Add(copy, Label("PICKUP MENU", 12, Red, true));
        Add(copy, Heading(category, 33), 4);
        var search = new DockPanel();
        Pin(center, Pad(search, 0, 16), Dock.Top);
        Pin(search, Pad(Label("Search", 14, Muted, true), 7, 0), Dock.Left);
        Pin(search, Btn("Clear", delegate { query.Clear(); }), Dock.Right);
        query = Add(search, Field());
        dishList = new StackPanel();
        dishScroll = Add(center, Scroll(dishList));
        query.TextChanged += delegate { DrawDishes(); dishScroll.ScrollToTop(); };
        DrawDishes();
        DrawBasket();
        StartKitchenTimer("Menu");
    }

    void DrawDishes()
    {
        dishList.Children.Clear();
        string last = null;
        string searchText = query.Text.Trim();
        // Promote rated dishes on the unfiltered menu and display each dish only once.
        var featured = new List<Dish>();
        if (category == "All items" && searchText.Length == 0) {
            featured = RankedDishes().ToList();
            if (featured.Count == 0) {
                Add(dishList, Pad(Heading("Top items", 22, Red), 0, 10));
                Add(dishList, Label("Dishes appear here after customers rate their collected orders.", 14, Muted));
            }
        }
        foreach (Dish item in featured.Concat(dishes.Except(featured)))
        {
            Dish d = item;
            bool liked = stars.Contains(d.Name);
            if (category == "Favourites" ? !liked : category != "All items" && category != d.Category) continue;
            if (d.Name.IndexOf(searchText, StringComparison.OrdinalIgnoreCase) < 0) continue;
            bool isFeatured = featured.Contains(d);
            string section = isFeatured ? "Top items" : d.Category;
            if (last != section && category != section)
                Add(dishList, Pad(Heading(section, 22, Red), 0, 10));
            last = section;
            var row = new DockPanel();
            var add = Pin(row, Btn(d.Available == 0 ? "Paused" : "+ Add",
                delegate { Adjust(d, 1); }, Mint, Green, 32), Dock.Right);
            add.IsEnabled = d.Available > 0;
            add.ToolTip = d.Available + " portions available";
            Pin(row, Pad(Label(Money(d.Price), 14, Green, true), 10, 0), Dock.Right);
            var thumbnail = new Image {
                Source = DishPhoto(d), Width = 70, Height = 70,
                Stretch = Stretch.UniformToFill, Margin = new Thickness(0, 0, 6, 0)
            };
            Pin(row, thumbnail, Dock.Left);
            var star = Pin(row, Btn(liked ? "♥" : "♡", delegate {
                stars = new HashSet<string>(Call("star", d.Id.ToString(), liked ? "no" : "yes").Split('\n'));
                DrawDishes();
            }, Clear, liked ? Red : Muted), Dock.Left);
            star.FontSize = 20;
            star.ToolTip = liked ? "Remove favourite" : "Save favourite";
            var product = Add(row, new StackPanel { VerticalAlignment = VerticalAlignment.Center });
            Add(product, Label(d.Name, 15, Green, true));
            ItemRating rating;
            if (itemRatings.TryGetValue(d.Name, out rating)) {
                Add(product, Label(rating.Average.ToString("0.0") + " ★  (" + rating.Count +
                    (rating.Count == 1 ? " rating)" : " ratings)"), 13, Muted), 3);
            }
            Add(dishList, Pad(row, 0, 8));
            Line(dishList);
        }
        if (last == null) {
            string empty = "No matching dishes in this category.";
            if (query.Text.Trim().Length == 0 && category == "Favourites")
                empty = "Select the heart beside a dish to save it here.";
            Add(dishList, Label(empty, 15, Muted), 20);
        }
    }
}
