// Sends café requests to the optional HTTP host and carries the current session token.

using System;
using System.IO;
using System.Net;
using System.Text;

internal sealed class RemoteCafe
{
    internal const string SessionHeader = "X-Cafe-Session";
    readonly Uri endpoint;
    string token;

    public RemoteCafe(string address)
    {
        endpoint = new Uri(ValidateAddress(address), "cafe");
    }

    // Accept a base server URL. Plain HTTP is reserved for local testing.
    internal static Uri ValidateAddress(string address)
    {
        Uri uri;
        if (!Uri.TryCreate(address.Trim(), UriKind.Absolute, out uri) ||
            (uri.Scheme != Uri.UriSchemeHttps && !(uri.Scheme == Uri.UriSchemeHttp && uri.IsLoopback)) ||
            uri.UserInfo.Length != 0 || uri.Query.Length != 0 || uri.Fragment.Length != 0 ||
            uri.AbsolutePath != "/")
            throw new ArgumentException("Use an HTTPS server address. HTTP is available for localhost tests only.");
        return uri;
    }

    public string Request(string action, string first, string second, string third)
    {
        var request = (HttpWebRequest)WebRequest.Create(endpoint);
        request.Method = "POST";
        request.AllowAutoRedirect = false;
        request.Timeout = 4000;
        request.ReadWriteTimeout = 4000;
        request.ContentType = "application/octet-stream";
        if (!string.IsNullOrEmpty(token)) request.Headers[SessionHeader] = token;
        try {
            using (var payload = new MemoryStream()) {
                // Write four length-prefixed UTF-8 strings in the same order the host reads them.
                using (var writer = new BinaryWriter(payload, Encoding.UTF8, true)) {
                    writer.Write(action);
                    writer.Write(first);
                    writer.Write(second);
                    writer.Write(third);
                }
                request.ContentLength = payload.Length;
                payload.Position = 0;
                using (var output = request.GetRequestStream()) payload.CopyTo(output);
            }
            using (var response = (HttpWebResponse)request.GetResponse())
            using (var reader = new StreamReader(response.GetResponseStream(), Encoding.UTF8)) {
                string next = response.Headers[SessionHeader];
                if (next != null) token = next;
                if (action == "logout") token = null;
                return reader.ReadToEnd();
            }
        } catch (WebException ex) {
            if (ex.Response != null) ex.Response.Close();
            throw new InvalidOperationException("Could not reach the café server. Check the connection and try again.", ex);
        }
    }
}
