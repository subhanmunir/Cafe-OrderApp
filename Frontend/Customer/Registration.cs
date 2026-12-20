// Guides the customer through contact details and role-specific account registration.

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
    void RegisterContact(string email = "", string phone = "", string name = "")
    {
        var form = EntryForm(true);
        Add(form, Heading("Create an account", 32), 6);
        Add(form, Label("Gmail address", 14, Green, true), 18);
        var emailField = Add(form, Field(), 6);
        emailField.Text = email;
        Add(form, Label("Phone number", 14, Green, true), 13);
        var phoneField = Add(form, Field(), 6);
        phoneField.Text = phone;
        Add(form, Label("Full name", 14, Green, true), 13);
        var nameField = Add(form, Field(), 6);
        nameField.Text = name;
        var error = Add(form, Label("", 13, Red), 8);
        var next = Add(form, Btn("Continue", delegate {
            string gmail = emailField.Text.Trim();
            string number = phoneField.Text.Trim();
            string fullName = nameField.Text.Trim();
            if (!Regex.IsMatch(gmail, @"^[^@\s]+@gmail\.com$", RegexOptions.IgnoreCase))
                error.Text = "Enter a Gmail address.";
            else if (!Regex.IsMatch(number, @"^\+?[0-9() -]+$") || !Regex.IsMatch(Regex.Replace(number, @"[^0-9]", ""), @"^[0-9]{7,15}$"))
                error.Text = "Enter a valid phone number.";
            else if (fullName.Length == 0 || fullName.IndexOfAny(new[] { '\t', '\r', '\n' }) >= 0)
                error.Text = "Enter your full name.";
            else RegisterRole(gmail, number, fullName);
        }, Green, White, 46), 8);
        next.IsDefault = true;
        Add(form, Btn("←  Sign in", Login, Clear, Red), 6);
        emailField.Focus();
    }

    // Keep the contact details while collecting the role, password, and CMS ID for students.
    void RegisterRole(string email, string phone, string name)
    {
        var form = EntryForm(true);
        Add(form, Heading("Account details", 32), 6);
        Add(form, Label("Are you a student?", 14, Green, true), 18);
        var role = Add(form, new ComboBox { ItemsSource = new[] { "Student", "Non-student" }, Height = 38,
            SelectedIndex = -1 }, 6);
        var cmsLabel = Add(form, Label("CMS ID", 14, Green, true), 13);
        var cms = Add(form, Field(), 6);
        cmsLabel.Visibility = cms.Visibility = Visibility.Collapsed;
        role.SelectionChanged += delegate { cmsLabel.Visibility = cms.Visibility = role.SelectedIndex == 0
            ? Visibility.Visible : Visibility.Collapsed; };
        Add(form, Label("Password", 14, Green, true), 13);
        var password = Add(form, Secret(), 6);
        var error = Add(form, Label("", 13, Red), 8);
        var submit = Add(form, Btn("Create account", delegate {
            if (role.SelectedIndex < 0) { error.Text = "Choose Student or Non-student."; return; }
            try {
                bool isStudent = role.SelectedIndex == 0;
                string details = email + "\t" + phone + "\t" + name;
                if (isStudent) details += "\t" + cms.Text.Trim();
                student = Call("registerprofile", isStudent ? "student" : "visitor", details, password.Password) == "student";
                identity = email;
                password.Clear();
                category = "All items";
                ChooseCafe();
            } catch (Exception ex) { error.Text = ex.Message; }
        }, Green, White, 46), 8);
        submit.IsDefault = true;
        Add(form, Btn("←  Contact details", delegate { RegisterContact(email, phone, name); }, Clear, Red), 6);
        role.Focus();
    }
}
