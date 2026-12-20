// Offers a single request method for the local DLL and the optional café server.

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
    [DllImport("cafe_core.dll", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    static extern IntPtr cafeRequest(string action, string first, string second, string third);

    static RemoteCafe remote;
    static bool connectionConfigured;

    static string Call(string action, string a = "", string b = "", string c = "")
    {
        // Read the server address once. The environment setting takes precedence over the file beside the app.
        if (!connectionConfigured) {
            string address = Environment.GetEnvironmentVariable("CAFE_SERVER_URL");
            string settings = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "cafe-server.txt");
            if (string.IsNullOrWhiteSpace(address) && File.Exists(settings)) address = File.ReadAllText(settings);
            if (!string.IsNullOrWhiteSpace(address)) remote = new RemoteCafe(address);
            connectionConfigured = true;
        }
        // Copy the native response into managed memory before the next request can overwrite it.
        string result = remote == null ? Marshal.PtrToStringAnsi(cafeRequest(action, a, b, c))
            : remote.Request(action, a, b, c);
        if (result.StartsWith("!")) throw new InvalidOperationException(result.Substring(1));
        return result.TrimEnd('\n');
    }
}
