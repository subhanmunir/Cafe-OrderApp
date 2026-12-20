// Handles customer sign-in by email or phone and staff sign-in for the selected counter.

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
    void Login()
    {
        var form = EntryForm(!staff);
        Add(form, Heading(staff ? cafe : "NUST Cafés", 48), 6);
        Add(form, Label(staff ? "Counter " + selectedCounter + " staff sign-in" : "Sign in to order for pickup", 17, Muted), 9);
        Add(form, Label(staff ? "Staff ID" : "Email or phone number", 14, Green, true), 22);
        var id = Add(form, Field(), 6);
        if (staff) {
            id.Text = "counter" + selectedCounter;
            id.IsReadOnly = true;
        }
        Add(form, Label("Password", 14, Green, true), 16);
        var password = Add(form, Secret(), 6);
        var error = Add(form, Label("", 13, Red), 6);
        var submit = Add(form, Btn("Sign in", delegate {
            try {
                string value = id.Text.Trim();
                if (staff) Call("login", "staff", value, password.Password);
                else student = Call("logincontact", "", value, password.Password) == "student";
                identity = value;
                password.Clear();
                category = "All items";
                if (staff) Navigate("Queue"); else ChooseCafe();
            } catch (Exception ex) { error.Text = ex.Message; }
        }, Green, White, 48), 12);
        submit.IsDefault = true;
        if (!staff) Add(form, Btn("Create an account", delegate { RegisterContact(); }, Clear, Red), 10);
        if (staff) Add(form, Btn("←  All counters", ChooseCounter), 6);
        if (staff) password.Focus(); else id.Focus();
    }
}
