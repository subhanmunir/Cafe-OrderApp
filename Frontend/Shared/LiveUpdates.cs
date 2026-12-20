// Refreshes customer stock counts and the staff kitchen board on a shared timer.

using System;
using System.Collections.Generic;
using System.Linq;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Threading;

public partial class CafeWindow
{
    readonly DispatcherTimer kitchenTimer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1) };

    // Availability rows follow the same order as the menu loaded at startup.
    bool ReadAvailability()
    {
        var rows = Call("availability").Split('\n');
        bool changed = false;
        for (int i = 0; i < dishes.Count; ++i) {
            long remaining = long.Parse(rows[i].Split('\t')[1]);
            if (dishes[i].Available != remaining) changed = true;
            dishes[i].Available = remaining;
        }
        return changed;
    }

    // Reuse the timer across pages and attach the tick handler once per start.
    void StartKitchenTimer(string screen)
    {
        kitchenPage = screen;
        kitchenTimer.Tick -= PollKitchen;
        kitchenTimer.Tick += PollKitchen;
        kitchenTimer.Start();
    }

    void PollKitchen(object sender, EventArgs e)
    {
        try {
            if (kitchenPage == "Menu") {
                if (ReadAvailability()) DrawDishes();
            } else {
                RefreshKitchen();
            }
        } catch (Exception ex) {
            if (kitchenPage != "Menu") kitchenError.Text = ex.Message;
            else walletButton.ToolTip = ex.Message;
        }
    }
}
