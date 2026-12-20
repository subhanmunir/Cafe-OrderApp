// Lets staff pick a counter and sign in to that counter's kitchen queue.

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
    int selectedCounter;

    void ChooseCounter()
    {
        var form = EntryForm(false);
        Add(form, Heading("Choose a counter", 36), 6);
        Add(form, Label(cafe, 15, Muted), 5);
        string[] categories = {
            "Pasta, desserts, rice, curry and breads", "Drinks, juices and shakes", "Burgers, wraps, sandwiches, pizza and shawarma",
            "BBQ, breakfast, fries, roll paratha, chicken roll and snacks"
        };
        for (int i = 0; i < categories.Length; ++i)
        {
            int counter = i + 1;
            Add(form, Btn("Counter " + counter, delegate { selectedCounter = counter; Login(); },
                Green, White, 38), 13);
            Add(form, Label(categories[i], 13, Muted), 4);
        }
        Add(form, Btn("←  All cafés", ChooseCafe), 14);
    }
}
