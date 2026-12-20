// Provides password changes and sign-out controls for the signed-in user.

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
    void AccountPage()
    {
        var sheet = Sheet("Account");
        Add(sheet, Label((staff ? "Staff    " : student ? "Student    " : "Non-student    ") + identity, 17, Muted), 12);
        if (!staff) {
            var keepAlerts = Add(sheet, new CheckBox {
                Content = "Keep pickup alerts running when I close this window",
                IsChecked = keepAlertsRunning, Foreground = Green, FontSize = 15
            }, 16);
            keepAlerts.Checked += delegate { keepAlertsRunning = true; };
            keepAlerts.Unchecked += delegate { keepAlertsRunning = false; };
            Add(sheet, Label("The café app stays in the Windows system tray. Use Exit there to quit.", 13, Muted), 6);
        }
        Add(sheet, Heading("Change password", 24), 26);
        var fields = new List<PasswordBox>();
        foreach (string label in new[] { "Current password", "New password", "Confirm new password" })
        {
            Add(sheet, Label(label, 14), 13);
            fields.Add(Add(sheet, Secret(), 4));
        }
        var status = Label("", 14, Muted);
        Add(sheet, Btn("Update password", delegate {
            status.Text = "";
            if (fields[1].Password != fields[2].Password) throw new Exception("New passwords must match.");
            Call("password", fields[0].Password, fields[1].Password);
            foreach (var field in fields) field.Clear();
            status.Text = "Password updated.";
        }, Green, White, 44), 19);
        Add(sheet, status, 8);
        Add(sheet, Btn("Log out", delegate {
            if (Total() > 0 && !Confirm("Log out and discard your cart?")) return;
            Call("logout");
            ResetCart();
            selectedOrder = null;
            notice = "";
            identity = "";
            ShowEntry();
        }, Mint, Red, 42), 14);
    }
}
