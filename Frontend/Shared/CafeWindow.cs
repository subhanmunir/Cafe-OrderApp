// Defines the shared WPF window, app startup, and state used by its customer and staff pages.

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

public partial class CafeWindow : Window
{
// The build selects the role for each executable from the same window source.
#if STAFF
    static readonly bool staff = true;
#else
    static readonly bool staff = false;
#endif

    class Dish
    {
        public int Id, Price, Count, Counter;
        public long Available;
        public string Name, Category;
    }
    readonly List<Dish> dishes = new List<Dish>();
    readonly BitmapImage photo = new BitmapImage();

    string cafe, identity, category = "All items", selectedOrder;
    bool student = true;

    DockPanel content;
    string notice = "";

    [STAThread]
    public static void Main()
    {
        Directory.SetCurrentDirectory(AppDomain.CurrentDomain.BaseDirectory);
        try { new Application().Run(new CafeWindow()); }
        catch (Exception e) { MessageBox.Show(e.GetBaseException().Message, "Concordia 2"); }
    }

    public CafeWindow()
    {
        UseLayoutRounding = true;
        FontFamily = new FontFamily("Segoe UI");
        Background = Paper;
        Width = Math.Min(1220, SystemParameters.WorkArea.Width);
        Height = Math.Min(814, SystemParameters.WorkArea.Height);
        MinWidth = Math.Min(900, Width);
        MinHeight = Math.Min(550, Height);
        WindowStartupLocation = WindowStartupLocation.CenterScreen;
        // The first row names the active café. The remaining rows define dishes in catalog order.
        var menu = Call("menu").Split('\n');
        cafe = menu[0];
        foreach (string line in menu.Skip(1))
        {
            var f = line.Split('\t');
            dishes.Add(new Dish { Id = dishes.Count + 1, Name = f[0], Price = int.Parse(f[1]),
                Category = f[2] == "RollParatha" ? "Roll paratha" : f[2], Counter = int.Parse(f[3]) });
        }
        photo.BeginInit();
        photo.StreamSource = typeof(CafeWindow).Assembly.GetManifestResourceStream("cover.png");
        photo.CacheOption = BitmapCacheOption.OnLoad;
        photo.EndInit();
        timer.Tick += delegate { RefreshStatus(); };
        if (!staff) Closing += KeepPickupAlerts;
        ShowEntry();
    }
}
