// Hosts the café command API and manages native sessions for remote desktop clients.

using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Net;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;

internal static class CafeHost
{
    [DllImport("cafe_core.dll", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    static extern IntPtr cafeOpenSession();
    [DllImport("cafe_core.dll", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    static extern void cafeCloseSession(IntPtr session);
    [DllImport("cafe_core.dll", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    static extern IntPtr cafeSessionRequest(IntPtr session, string action, string first, string second, string third);

    sealed class Session
    {
        public IntPtr Handle = cafeOpenSession();
        public DateTime Expires = DateTime.UtcNow.AddHours(8);
    }

    sealed class Attempts
    {
        public int Failures;
        public DateTime Expires = DateTime.UtcNow.AddMinutes(5);
    }

    static readonly Dictionary<string, Session> sessions = new Dictionary<string, Session>();
    static readonly Dictionary<IPAddress, Attempts> failures = new Dictionary<IPAddress, Attempts>();
    static readonly RandomNumberGenerator rng = RandomNumberGenerator.Create();

    static int Main(string[] args)
    {
        if (args.Length != 2) {
            Console.Error.WriteLine("Usage: cafe_host <HTTPS address ending in /> <data directory>");
            return 1;
        }
        try {
            Uri prefix = RemoteCafe.ValidateAddress(args[0]);
            Directory.SetCurrentDirectory(args[1]);
            if (!File.Exists("menus.txt")) throw new IOException("The data directory must contain menus.txt.");
            IntPtr startup = cafeOpenSession();
            try {
                string menu = Marshal.PtrToStringAnsi(cafeSessionRequest(startup, "menu", "", "", ""));
                if (menu.StartsWith("!")) throw new IOException(menu.Substring(1));
            } finally {
                cafeCloseSession(startup);
            }
            using (var hostLock = new FileStream(".host.lock", FileMode.OpenOrCreate, FileAccess.Write, FileShare.None))
            using (var listener = new HttpListener()) {
                listener.Prefixes.Add(prefix.AbsoluteUri);
                listener.Start();
                Console.WriteLine("Café host listening on " + prefix.AbsoluteUri);
                // Serialize requests because the native menu and file-backed kitchen are shared.
                while (true) {
                    var context = listener.GetContext();
                    try { Serve(context); }
                    catch (IOException) { context.Response.Abort(); }
                    catch (HttpListenerException) { context.Response.Abort(); }
                }
            }
        } catch (Exception ex) {
            Console.Error.WriteLine(ex.Message);
            return 1;
        } finally {
            foreach (var session in sessions.Values) cafeCloseSession(session.Handle);
        }
    }

    static void Serve(HttpListenerContext context)
    {
        var request = context.Request;
        var response = context.Response;
        DateTime now = DateTime.UtcNow;
        foreach (var expired in sessions.Where(entry => entry.Value.Expires <= now).Select(entry => entry.Key).ToList())
            RemoveSession(expired);
        foreach (var expired in failures.Where(entry => entry.Value.Expires <= now).Select(entry => entry.Key).ToList())
            failures.Remove(expired);
        if (request.HttpMethod != "POST" || request.Url.AbsolutePath != "/cafe" || request.ContentLength64 < 4 ||
            request.ContentLength64 > 8192) {
            response.StatusCode = 400;
            response.Close();
            return;
        }
        string action, first, second, third;
        try {
            // Bound bytes before decoding lengths supplied by the request.
            using (var payload = new MemoryStream()) {
                byte[] bytes = new byte[request.ContentLength64];
                int offset = 0;
                while (offset < bytes.Length) {
                    int read = request.InputStream.Read(bytes, offset, bytes.Length - offset);
                    if (read == 0) throw new EndOfStreamException();
                    offset += read;
                }
                payload.Write(bytes, 0, bytes.Length);
                payload.Position = 0;
                using (var reader = new BinaryReader(payload, Encoding.UTF8)) {
                    action = reader.ReadString();
                    first = reader.ReadString();
                    second = reader.ReadString();
                    third = reader.ReadString();
                    if (payload.Position != payload.Length) throw new FormatException();
                }
            }
        } catch (FormatException) {
            response.StatusCode = 400;
            response.Close();
            return;
        }
        if (new[] { action, first, second, third }.Any(value => value.IndexOf('\0') >= 0)) {
            response.StatusCode = 400;
            response.Close();
            return;
        }
        string token = request.Headers[RemoteCafe.SessionHeader];
        if (action == "logout") {
            if (token != null) RemoveSession(token);
            Write(response, "");
            return;
        }
        bool login = action == "logincontact" || action == "registerprofile" || (action == "login" && first == "staff");
        bool publicRead = action == "menu" || action == "itemratings";
        if (login && sessions.Count >= 512) {
            Write(response, "!The café server is busy. Try again later.");
            return;
        }
        IPAddress address = request.RemoteEndPoint.Address;
        Attempts attempts;
        if (login && failures.TryGetValue(address, out attempts) && attempts.Failures >= 12) {
            Write(response, "!Too many failed sign-ins. Try again in a few minutes.");
            return;
        }
        Session session;
        // | login;|Public reads and sign-in attempts start with temporary sessions. Successful sign-in keeps its session for later requests.
        bool temporary = publicRead || login;
        if (temporary) session = new Session();
        else if (token == null || !sessions.TryGetValue(token, out session) || action == "login" || action == "register") {
            Write(response, "!Sign in again to continue.");
            return;
        }
        try {
            string result = Marshal.PtrToStringAnsi(cafeSessionRequest(session.Handle, action, first, second, third));
            if (login && !result.StartsWith("!")) {
                if (token != null) RemoveSession(token);
                byte[] random = new byte[32];
                rng.GetBytes(random);
                token = Convert.ToBase64String(random);
                sessions.Add(token, session);
                temporary = false;
                response.Headers[RemoteCafe.SessionHeader] = token;
            } else if (login) {
                if (!failures.TryGetValue(address, out attempts)) failures[address] = attempts = new Attempts();
                attempts.Failures++;
            }
            Write(response, result);
        } finally {
            if (temporary) cafeCloseSession(session.Handle);
        }
    }

    // Release the native handle when a session expires or the client signs out.
    static void RemoveSession(string token)
    {
        Session session;
        if (sessions.TryGetValue(token, out session)) {
            sessions.Remove(token);
            cafeCloseSession(session.Handle);
        }
    }

    static void Write(HttpListenerResponse response, string message)
    {
        byte[] bytes = Encoding.UTF8.GetBytes(message);
        response.Headers["Cache-Control"] = "no-store";
        response.ContentType = "text/plain; charset=utf-8";
        response.Close(bytes, false);
    }
}
