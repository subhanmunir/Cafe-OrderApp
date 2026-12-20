// Displays the demo wallet balance and transaction history.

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
    long balance;
    Button walletButton;

    // The first response line is the balance. Any following lines are dated transactions.
    string[] RefreshBalance()
    {
        var wallet = Call("wallet").Split('\n');
        balance = long.Parse(wallet[0]);
        walletButton.Content = "Wallet    " + Money(balance);
        return wallet;
    }

    void WalletPage(string[] wallet)
    {
        var sheet = Sheet("Wallet");
        Add(sheet, Heading(Money(balance), 40, Red), 14);
        Add(sheet, Label("Available for café orders", 15, Muted), 12);
        Add(sheet, Heading("Transactions", 25), 32);
        foreach (var line in wallet.Skip(1))
        {
            var f = line.Split('\t');
            long n = long.Parse(f[2]);
            var row = Row(Label(f[1] + "\n" + f[0], 14), Label((n < 0 ? "− " : "+ ") + Money(Math.Abs(n)), 16, n < 0 ? Red : Green, true));
            Add(sheet, Pad(row, 0, 14));
            Line(sheet);
        }
    }
}
