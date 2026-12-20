// Polls customer orders and delivers pickup alerts in the window and Windows notification area.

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
    readonly DispatcherTimer timer = new DispatcherTimer { Interval = TimeSpan.FromSeconds(1) };

    string customerPage, readyOrder, displayedOrderStatuses;
    Border readyBanner;
    TextBlock readyMessage;
    readonly HashSet<string> alertedOrders = new HashSet<string>();
    System.Windows.Forms.NotifyIcon readyIcon;
    bool keepAlertsRunning, exitRequested;

    void OpenReadyOrder()
    {
        if (readyOrder == null || string.IsNullOrEmpty(identity)) return;
        selectedOrder = readyOrder;
        ShowCustomerWindow();
        Navigate("Orders");
    }

    void ShowCustomerWindow()
    {
        Show();
        if (WindowState == WindowState.Minimized) WindowState = WindowState.Normal;
        Activate();
    }

    // Hide the main window on close while the customer has background pickup alerts enabled.
    void KeepPickupAlerts(object sender, CancelEventArgs e)
    {
        if (exitRequested || !keepAlertsRunning || !timer.IsEnabled || string.IsNullOrEmpty(identity)) return;
        EnsureReadyIcon();
        readyIcon.Visible = true;
        Hide();
        e.Cancel = true;
    }

    void EnsureReadyIcon()
    {
        if (readyIcon != null) return;
        var tray = new System.Windows.Forms.ContextMenuStrip();
        tray.Items.Add("Open Café", null, delegate { Dispatcher.BeginInvoke(new Action(ShowCustomerWindow)); });
        tray.Items.Add("Exit", null, delegate {
            Dispatcher.BeginInvoke(new Action(delegate { exitRequested = true; Close(); }));
        });
        readyIcon = new System.Windows.Forms.NotifyIcon {
            Icon = System.Drawing.SystemIcons.Information, Text = "Concordia 2 orders", ContextMenuStrip = tray
        };
        readyIcon.DoubleClick += delegate { Dispatcher.BeginInvoke(new Action(ShowCustomerWindow)); };
        readyIcon.BalloonTipClicked += delegate { Dispatcher.BeginInvoke(new Action(OpenReadyOrder)); };
        Closed += delegate { timer.Stop(); readyIcon.Dispose(); tray.Dispose(); };
    }

    void NotifyReady(int count)
    {
        EnsureReadyIcon();
        readyIcon.Visible = true;
        readyIcon.ShowBalloonTip(6000, cafe,
            count == 1 ? "Your order is ready for pickup." : count + " orders are ready for pickup.",
            System.Windows.Forms.ToolTipIcon.Info);
    }

    static bool IsReady(string status)
    {
        return status == "Ready for pickup" || status == "Ready";
    }

    void RefreshStatus()
    {
        try {
            var orders = Receipts();
            if (customerPage == "Orders")
            {
                var selected = orders.FirstOrDefault(o => o.Info[1] == selectedOrder);
                if (displayedOrderStatuses != OrderStatuses(orders)) Navigate("Orders");
                if (selected != null) progress.Text = selected.Info[5];
            }
            var ready = orders.Where(o => IsReady(o.Info[4])).ToList();
            readyOrder = ready.Count > 0 ? ready[0].Info[1] : null;
            readyBanner.Visibility = readyOrder == null ? Visibility.Collapsed : Visibility.Visible;
            readyMessage.Text = ready.Count == 1 ? "Order #" + readyOrder + " is ready for pickup."
                : ready.Count + " orders are ready for pickup.";
            if (readyOrder == null && readyIcon != null && IsVisible) readyIcon.Visible = false;
            // Use the order number to show each ready notification only once per sign-in.
            int newlyReady = ready.Count(o => alertedOrders.Add(o.Info[1]));
            if (newlyReady > 0) NotifyReady(newlyReady);
        } catch (Exception) {
            if (customerPage == "Orders" && progress != null)
                progress.Text = "Couldn’t refresh your order. Retrying automatically…";
        }
    }
}
