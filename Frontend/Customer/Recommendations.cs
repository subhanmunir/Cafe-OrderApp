// Builds personalized suggestions from order frequency and popular picks from customer ratings.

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
    readonly Dictionary<string, ItemRating> itemRatings = new Dictionary<string, ItemRating>();
    class ItemRating
    {
        public long Count;
        public decimal Average;
    }

    // Match historic dish names to the current menu before displaying recommendations.
    void AddFrequentlyOrdered(StackPanel parent)
    {
        var counts = new Dictionary<string, long>();
        try {
            foreach (var line in Call("frequentitems").Split(new[] { '\n' }, StringSplitOptions.RemoveEmptyEntries)) {
                var fields = line.Split('\t');
                counts.Add(fields[0], long.Parse(fields[1]));
            }
        } catch (InvalidOperationException) {
            return;
        }
        var favourites = dishes.Where(dish => counts.ContainsKey(dish.Name))
            .OrderByDescending(dish => counts[dish.Name]).ThenBy(dish => dish.Name).Take(3).ToList();
        if (favourites.Count == 0) return;
        Add(parent, Heading("Most ordered by you", 25), 24);
        var cards = Add(parent, new System.Windows.Controls.Primitives.UniformGrid { Columns = 3 }, 10);
        foreach (var dish in favourites) {
            var row = new DockPanel();
            Pin(row, new Image { Source = DishPhoto(dish), Width = 48, Height = 48,
                Margin = new Thickness(0, 0, 10, 0) }, Dock.Left);
            var copy = Add(row, new StackPanel { VerticalAlignment = VerticalAlignment.Center });
            Add(copy, Label(dish.Name, 14, Green, true));
            Add(copy, Label("Ordered " + counts[dish.Name] + " times", 13, Muted), 3);
            var action = Btn("", delegate { Navigate("Menu"); query.Text = dish.Name; }, Mint, Green, 68);
            action.Content = row;
            action.HorizontalContentAlignment = HorizontalAlignment.Stretch;
            action.Margin = new Thickness(0, 0, 8, 0);
            System.Windows.Automation.AutomationProperties.SetName(action, "View " + dish.Name);
            Add(cards, action);
        }
    }

    void ReadItemRatings()
    {
        itemRatings.Clear();
        foreach (var line in Call("itemratings").Split(new[] { '\n' }, StringSplitOptions.RemoveEmptyEntries)) {
            var fields = line.Split('\t');
            long count = long.Parse(fields[2]);
            itemRatings.Add(fields[0], new ItemRating { Count = count, Average = (decimal)long.Parse(fields[1]) / count });
        }
    }

    // Rank currently listed dishes by average rating, with rating count used to break ties.
    IEnumerable<Dish> RankedDishes()
    {
        return dishes.Where(d => itemRatings.ContainsKey(d.Name))
            .OrderByDescending(d => itemRatings[d.Name].Average)
            .ThenByDescending(d => itemRatings[d.Name].Count)
            .ThenBy(d => d.Name);
    }
}
