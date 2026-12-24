// OwOTails-Worgen.exe: downloads the Cataclysm worgen from another project on GitHub (or takes it out of a zip of it), turns it into the format of the 1.12 client and
// puts it where OwOTails.dll looks for it (Interface\AddOns\OwOTails). Nothing of Blizzard's is in here; client.txt and files.txt hold only names and numbers.
//   OwOTails-Worgen.exe                                    a window
//   OwOTails-Worgen.exe <zip, folder or web> [game folder]  the same with these filled in
//   OwOTails-Worgen.exe /quiet <zip, folder or web> <game folder> [result file]
using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("OwO Tails: Cataclysm worgen installer")]
[assembly: AssemblyProduct("OwO Tails")]
[assembly: AssemblyVersion("1.0.0.0")]

class Problem : Exception { public Problem(string s) : base(s) { } }

// ---- the download: a zip, or the folder it was unpacked to
abstract class Source : IDisposable {
    public Dictionary<string, string> Files = new Dictionary<string, string>();      // path below the patch folder in lower case -> its own name
    public abstract byte[] Read(string own);
    public virtual void Dispose() { }
    public byte[] Get(string path) { string own; return Files.TryGetValue(path.ToLowerInvariant(), out own) ? Read(own) : null; }
    public byte[] Need(string path) { byte[] b = Get(path); if (b == null) throw new Problem("This download has no " + path + ". Is it the right one, and complete?"); return b; }
    public IEnumerable<string> In(string dir) { dir = dir.ToLowerInvariant() + "/"; return Files.Keys.Where(k => k.StartsWith(dir) && k.IndexOf('/', dir.Length) < 0).Select(k => k.Substring(dir.Length)).OrderBy(k => k, StringComparer.Ordinal); }
    protected void Index(IEnumerable<string> names) {
        const string mark = "character/worgen/male/worgenmale.m2";
        var all = names.Select(n => new { own = n, low = n.Replace('\\', '/').ToLowerInvariant() }).ToList();
        var hit = all.FirstOrDefault(n => n.low == mark || n.low.EndsWith("/" + mark));
        if (hit == null) throw new Problem("There is no worgen in this. Please choose the zip from the download page, as it is.");
        string root = hit.low.Substring(0, hit.low.Length - mark.Length);
        foreach (var n in all) if (n.low.StartsWith(root) && !n.low.EndsWith("/")) Files[n.low.Substring(root.Length)] = n.own;
    }
    public static Source Open(string path) {
        if (Directory.Exists(path)) return new FolderSource(path);
        if (!File.Exists(path)) throw new Problem("Can't find " + path);
        try { return new ZipSource(path); } catch (InvalidDataException) { throw new Problem("This is not a zip, or the download was cut off. Please download it again."); }
    }
}
class ZipSource : Source {
    readonly ZipArchive zip; readonly Dictionary<string, ZipArchiveEntry> at = new Dictionary<string, ZipArchiveEntry>();
    public ZipSource(string path) { zip = ZipFile.OpenRead(path); foreach (var e in zip.Entries) at[e.FullName] = e; Index(at.Keys); }
    public override byte[] Read(string own) { var e = at[own]; using (var s = e.Open()) using (var m = new MemoryStream((int)e.Length)) { s.CopyTo(m); return m.ToArray(); } }
    public override void Dispose() { zip.Dispose(); }
}
class FolderSource : Source {
    readonly string root;
    public FolderSource(string path) { root = path.TrimEnd('\\', '/') + "\\"; Index(Directory.GetFiles(root, "*", SearchOption.AllDirectories).Select(f => f.Substring(root.Length))); }
    public override byte[] Read(string own) { return File.ReadAllBytes(root + own); }
}

// The same files straight from GitHub: only the ones needed, at one fixed version, each checked against its fingerprint
class WebSource : Source {
    readonly Dictionary<string, string[]> about = new Dictionary<string, string[]>(); readonly string from, cache = Path.Combine(Path.GetTempPath(), "OwOTails-Worgen"); bool done;
    string Kept(string own) { return Path.Combine(cache, about[own][0]); }
    static string Print(byte[] b) { using (var h = SHA1.Create()) { byte[] head = Encoding.ASCII.GetBytes("blob " + b.Length + "\0"); h.TransformBlock(head, 0, head.Length, null, 0); h.TransformFinalBlock(b, 0, b.Length); return string.Concat(h.Hash.Select(x => x.ToString("x2"))); } }
    bool Have(string own) { string f = Kept(own); try { return File.Exists(f) && Print(File.ReadAllBytes(f)) == about[own][0]; } catch (IOException) { return false; } }
    void Fetch(string own) {
        if (Have(own)) return;
        for (int n = 1; ; ++n) try {
            var r = (HttpWebRequest)WebRequest.Create(from + own); r.UserAgent = "OwOTails-Worgen"; r.Timeout = r.ReadWriteTimeout = 30000; byte[] b;
            using (var a = r.GetResponse()) using (var s = a.GetResponseStream()) using (var m = new MemoryStream()) { s.CopyTo(m); b = m.ToArray(); }
            if (Print(b) != about[own][0]) throw new IOException("damaged on the way"); File.WriteAllBytes(Kept(own), b); return;
        } catch (Exception e) {
            if (!(e is WebException || e is IOException)) throw;
            if (n == 4) throw new Problem("The download stopped: " + e.Message + "\nCheck your connection and press Install again: it goes on where it stopped. Or use the zip.");
            Thread.Sleep(n * 1500);
        }
    }
    public WebSource(Action<int, string> step) {
        ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12; ServicePointManager.DefaultConnectionLimit = 8; Directory.CreateDirectory(cache); long all = 0, got = 0;
        using (var r = new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("files.txt"))) { from = r.ReadLine(); for (string l; (l = r.ReadLine()) != null; ) { string[] p = l.Split(new[] { ' ' }, 3); about[p[2]] = p; all += long.Parse(p[1]); } }
        Index(about.Keys); var left = new Queue<string>(about.Keys); Exception bad = null; var crew = new List<Thread>();
        for (int i = 0; i < 8; ++i) { var t = new Thread(() => {
            for (;;) {
                string own; lock (left) { if (bad != null || left.Count == 0) return; own = left.Dequeue(); }
                try { Fetch(own); } catch (Exception e) { lock (left) if (bad == null) bad = e; return; }
                lock (left) { got += long.Parse(about[own][1]); step((int)(got * 60 / all), string.Format("Downloading: {0} of {1} MB", got / 1000000, all / 1000000)); }
            } }) { IsBackground = true }; crew.Add(t); t.Start(); }
        foreach (var t in crew) t.Join(); if (bad is Problem) throw bad; if (bad != null) throw new Problem("The download stopped: " + bad.Message);
    }
    public override byte[] Read(string own) { return File.ReadAllBytes(Kept(own)); }
    public void Finished() { done = true; }
    public override void Dispose() { if (done) try { Directory.Delete(cache, true); } catch (IOException) { } catch (UnauthorizedAccessException) { } }
}

// ---- a 3.3.5 model (version 264, with .skin and .anim files beside it) as a 1.12 one (version 256)
class Like {      // of a model of the 1.12 client: its animations, what it plays in place of missing ones, and its gear pieces
    public HashSet<int> Known, Pieces; public int[][] Play;
    public Like(string s) {
        string[] p = s.Split('|'); Func<string, int[]> list = t => t.Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries).Select(int.Parse).ToArray();
        Known = new HashSet<int>(list(p[0])); Pieces = new HashSet<int>(list(p[2]));
        Play = p[1].Split(new[] { ' ' }, StringSplitOptions.RemoveEmptyEntries).Select(x => x.Split(',').Select(int.Parse).ToArray()).ToArray();
    }
}
class Bytes {
    readonly MemoryStream m = new MemoryStream();
    public Bytes U16(int v) { m.WriteByte((byte)v); m.WriteByte((byte)(v >> 8)); return this; }
    public Bytes U32(long v) { return U16((int)(v & 65535)).U16((int)(v >> 16 & 65535)); }
    public Bytes F(params float[] v) { foreach (float x in v) Add(BitConverter.GetBytes(x)); return this; }
    public Bytes Add(byte[] b) { m.Write(b, 0, b.Length); return this; }
    public Bytes Add(byte[] b, int at, int n) { m.Write(b, at, n); return this; }
    public byte[] Done() { return m.ToArray(); }
}
class Model {
    class Same : IEqualityComparer<byte[]> {
        public bool Equals(byte[] a, byte[] b) { if (a.Length != b.Length) return false; for (int i = 0; i < a.Length; ++i) if (a[i] != b[i]) return false; return true; }
        public int GetHashCode(byte[] a) { unchecked { uint h = 2166136261; foreach (byte x in a) h = (h ^ x) * 16777619; return (int)h; } }
    }
    const int Gap = 3333;                                 // empty time between two animations, as in the game's own files
    readonly byte[] d; readonly Func<string, byte[]> beside; readonly MemoryStream o = new MemoryStream(); readonly Dictionary<byte[], int> have = new Dictionary<byte[], int>(new Same());
    readonly int seqs, seqAt; readonly Dictionary<int, byte[]> files = new Dictionary<int, byte[]>(); List<int> order; readonly Dictionary<int, long> start = new Dictionary<int, long>();
    static int I(byte[] b, int at) { return BitConverter.ToInt32(b, at); }
    static int U(byte[] b, int at) { return BitConverter.ToUInt16(b, at); }
    static int S(byte[] b, int at) { return BitConverter.ToInt16(b, at); }
    static void Must(bool ok, string what) { if (!ok) throw new Problem("A model in the download is not as expected (" + what + ")."); }
    static byte[] Part(byte[] b, int at, int n) { var r = new byte[n]; Buffer.BlockCopy(b, at, r, 0, n); return r; }

    // beside: the file with this ending next to the model ("00.skin", "0004-00.anim"), or null
    Model(byte[] model, Func<string, byte[]> besideIt) {
        d = model; beside = besideIt; Must(d.Length > 0x130 && I(d, 0) == 0x3032444D && I(d, 4) == 264, "not a 3.3.5 model"); seqs = I(d, 0x1c); seqAt = I(d, 0x20);
    }
    int Id(int i) { return U(d, seqAt + i * 64); }
    int Sub(int i) { return U(d, seqAt + i * 64 + 2); }
    long Long(int i) { return BitConverter.ToUInt32(d, seqAt + i * 64 + 4); }
    int Flags(int i) { return I(d, seqAt + i * 64 + 12); }
    int Next(int i) { return S(d, seqAt + i * 64 + 60); }
    int Alias(int i) { return U(d, seqAt + i * 64 + 62); }
    int Real(int i) { for (int n = 0; n < 9; ++n) if ((Flags(i) & 0x40) != 0 && Alias(i) != i && Alias(i) < seqs) i = Alias(i); return i; }      // an animation may only point to another one
    byte[] KeysIn(int i) {
        if ((Flags(i) & 0x20) != 0) return d;
        byte[] f; if (!files.TryGetValue(i, out f)) files[i] = f = beside(string.Format("{0:0000}-{1:00}.anim", Id(i), Sub(i))); return f;
    }
    List<byte[]> Rows(int at, int size) { int n = I(d, at), a = I(d, at + 4); var r = new List<byte[]>(); for (int i = 0; i < n; ++i) r.Add(Part(d, a + i * size, size)); return r; }

    int Add(byte[] x) {                                   // the same block is written once
        if (x.Length == 0) return 0;
        int at; if (have.TryGetValue(x, out at)) return at;
        o.Position = o.Length; while (o.Length % 16 != 0) o.WriteByte(0);
        at = (int)o.Length; o.Write(x, 0, x.Length); have[x] = at; return at;
    }
    void Ref(int at, int n, byte[] x) { int a = n > 0 ? Add(x) : 0; o.Position = at; o.Write(BitConverter.GetBytes(n), 0, 4); o.Write(BitConverter.GetBytes(a), 0, 4); }
    void Block(int at, List<byte[]> rows) { var b = new Bytes(); foreach (var r in rows) b.Add(r); Ref(at, rows.Count, b.Done()); }

    static byte[] Turns(byte[] f, int at, int n) {        // packed rotations as four floats
        var r = new byte[n * 2]; var v = new double[4];
        for (int i = 0; i < n / 8; ++i) {
            double sum = 0; for (int k = 0; k < 4; ++k) { double x = S(f, at + i * 8 + k * 2); x = (x < 0 ? x + 32768 : x - 32767) / 32767; v[k] = x; sum += x * x; }
            double len = Math.Max(1e-9, Math.Sqrt(sum)); for (int k = 0; k < 4; ++k) Buffer.BlockCopy(BitConverter.GetBytes((float)(v[k] / len)), 0, r, i * 16 + k * 4, 4);
        }
        return r;
    }
    class Keys { public List<long> T = new List<long>(); public List<byte[]> V = new List<byte[]>(); }
    Keys Get(int t, int k, int i, byte[] f, int size, int w, bool quat, bool ev) {
        int n = I(d, t + 8 * i), a = I(d, t + 8 * i + 4); if (n == 0 || f == null) return null;
        Must(a >= 0 && a + 4L * n <= f.Length, "keys outside the file"); var r = new Keys(); int b = 0;
        if (!ev) { n = Math.Min(n, I(d, k + 8 * i)); b = I(d, k + 8 * i + 4); Must(b >= 0 && b + (long)n * size <= f.Length, "values outside the file"); if (n == 0) return null; }
        for (int j = 0; j < n; ++j) r.T.Add(BitConverter.ToUInt32(f, a + 4 * j));
        if (!ev) { byte[] v = quat ? Turns(f, b, n * size) : Part(f, b, n * size); for (int j = 0; j < n; ++j) r.V.Add(Part(v, j * w, w)); }
        return r;
    }
    byte[] Done(int how, int g, List<long[]> R, List<long> T, List<byte[]> K, bool ev) {
        var h = new Bytes().U16(how).U16(g); var x = new Bytes(); foreach (var r in R) x.U32(r[0]).U32(r[1]);
        h.U32(R.Count).U32(R.Count > 0 ? Add(x.Done()) : 0); x = new Bytes(); foreach (long t in T) x.U32(t);
        h.U32(T.Count).U32(T.Count > 0 ? Add(x.Done()) : 0); if (ev) return h.Done(); x = new Bytes(); foreach (var v in K) x.Add(v);
        return h.U32(T.Count).U32(T.Count > 0 ? Add(x.Done()) : 0).Done();
    }
    // The 20 bytes of a track at p in buf (12 for an event) as a 1.12 one: all animations on one time line, with a range of keys for each.
    // always: a colour or opacity without keys counts as nought in 1.12, so it gets one
    byte[] Track(byte[] buf, int p, int size, byte[] empty, bool quat = false, bool ev = false, bool always = false) {
        int how = U(buf, p), g = S(buf, p + 2), nt = I(buf, p + 4), t = I(buf, p + 8), k = ev ? 0 : I(buf, p + 16); if (how > 1) size *= 3; int w = quat ? size * 2 : size;
        byte[] pad = ev ? new byte[0] : quat ? new Bytes().F(0, 0, 0, 1).Done() : empty; var none = new List<long[]>();
        Func<byte[]> still = () => always ? Done(how, g, none, new List<long> { 0 }, new List<byte[]> { empty }, ev) : Done(how, g, none, new List<long>(), new List<byte[]>(), ev);
        if (g >= 0 || nt <= 1) {                          // runs by itself, or never changes
            Keys q = nt > 0 ? Get(t, k, 0, d, size, w, quat, ev) : null; return q != null ? Done(how, g, none, q.T, q.V, ev) : still();
        }
        var R = new List<long[]>(); var T = new List<long>(); var K = new List<byte[]>(); var at = new Dictionary<int, long[]>(); bool any = false;
        foreach (int i in order) {
            int j = Real(i); long[] r; if (at.TryGetValue(j, out r)) { R.Add(r); continue; }
            Keys q = j < nt ? Get(t, k, j, KeysIn(j), size, w, quat, ev) : null; long len = Long(j), s = start[j]; int n = T.Count;
            if (ev) { if (q != null) { T.AddRange(q.T.Select(x => x + s)); any = true; } r = new long[] { n, T.Count }; }
            else {
                if (q != null) any = true; else { q = new Keys(); q.T.Add(0); var v = new Bytes(); for (int z = 0; z < w / pad.Length; ++z) v.Add(pad); q.V.Add(v.Done()); }
                if (q.T.Any(x => x > len) && q.T.Any(x => x <= len)) { var c = new Keys(); for (int z = 0; z < q.T.Count; ++z) if (q.T[z] <= len) { c.T.Add(q.T[z]); c.V.Add(q.V[z]); } q = c; }
                if (q.T[0] > 0) { q.T.Insert(0, 0); q.V.Insert(0, q.V[0]); }
                long last = q.T[q.T.Count - 1]; if (last < len || q.T.Count == 1) { q.T.Add(Math.Max(len, last + 1)); q.V.Add(q.V[q.V.Count - 1]); }      // the first and last moment always have a key
                T.AddRange(q.T.Select(x => x + s)); K.AddRange(q.V); r = new long[] { n, T.Count - 1 };
            }
            at[j] = r; R.Add(r);
        }
        if (!any && !ev) return still();
        R.Add(new long[] { 0, 0 }); return Done(how, g, R, T, K, ev);
    }

    // item: for a helmet, says whether the client has a texture: every piece is kept, layers with an unknown texture and particles are not.
    // body: where the camera for the whole figure stands and looks
    public static byte[] Convert(byte[] model, Func<string, byte[]> beside, Like like, int[] views, Func<string, bool> item, float[] body) { return new Model(model, beside).Run(like, views, item, body); }
    byte[] Run(Like like, int[] views, Func<string, bool> item, float[] body) {
        order = Enumerable.Range(0, seqs).Where(i => like.Known.Contains(Id(i))).ToList(); var now = new Dictionary<int, int>(); for (int k = 0; k < order.Count; ++k) now[order[k]] = k; long clock = Gap;
        foreach (int i in order.Select(Real)) if (!start.ContainsKey(i)) { start[i] = clock; clock += Long(i) + Gap; }      // also what only another one points to
        o.Write(new Bytes().U32(0x3032444D).U32(256).Done(), 0, 8); o.SetLength(0x144); Ref(8, I(d, 8), Part(d, I(d, 12), I(d, 8)));
        byte[] zero3 = new Bytes().F(0, 0, 0).Done(), one3 = new Bytes().F(1, 1, 1).Done(), full = { 255, 127 };
        Block(0x14, Rows(0x14, 4)); var A = new List<byte[]>(); var first = new SortedDictionary<int, int>();
        foreach (int i in order) {
            int j = Real(i), nxt = Next(i), al; while (nxt >= 0 && !now.ContainsKey(nxt)) nxt = Next(nxt); if (!now.TryGetValue(j, out al)) al = now[i];
            A.Add(new Bytes().Add(d, seqAt + i * 64, 4).U32(start[j]).U32(start[j] + Long(j)).Add(d, seqAt + i * 64 + 8, 52).U16(nxt >= 0 ? now[nxt] : -1).U16(al).Done());
        }
        Block(0x1c, A); for (int k = 0; k < order.Count; ++k) if (Sub(order[k]) == 0 || !first.ContainsKey(Id(order[k]))) first[Id(order[k])] = k;
        Block(0x24, Enumerable.Range(0, first.Keys.Max() + 1).Select(i => new Bytes().U16(first.ContainsKey(i) ? first[i] : -1).Done()).ToList()); var play = new List<byte[]>();
        for (int i = 0; i < like.Play.Length; ++i) {      // what to play in place of an animation that isn't there
            int a = like.Play[i][0], f = like.Play[i][1]; if (first.ContainsKey(i) && a == i) f = 0;
            for (int z = 0; z < 9 && !first.ContainsKey(a); ++z) { int b = a < like.Play.Length ? like.Play[a][0] : 0; f = a < like.Play.Length ? like.Play[a][1] : 0; a = b != a ? b : 0; }
            play.Add(new Bytes().U16(first.ContainsKey(a) ? a : 0).U16(f).Done());
        }
        Block(0x2c, play);
        Block(0x34, Rows(0x2c, 88).Select(b => new Bytes().Add(b, 0, 12).Add(Track(b, 16, 12, zero3)).Add(Track(b, 36, 8, null, quat: true)).Add(Track(b, 56, 12, one3)).Add(b, 76, 12).Done()).ToList()); Block(0x3c, Rows(0x34, 2));

        var tex = Rows(0x50, 16); int[] kind = tex.Select(x => I(x, 0)).ToArray(), look = Rows(0x80, 2).Select(x => U(x, 0)).ToArray();
        var name = tex.Select(x => { int a = I(x, 12), n = 0; while (n < I(x, 8) && d[a + n] != 0) ++n; return Part(d, a, n); }).ToArray();
        var keep = Enumerable.Range(0, kind.Length).Where(i => new[] { 1, 2, 6, 8 }.Contains(kind[i]) && !kind.Take(i).Contains(kind[i]) || item != null && kind[i] == 0 && item(Encoding.GetEncoding(28591).GetString(name[i]))).ToList();      // guild emblems and the death knight's eyes are for newer clients
        if (keep.Count == 0) return null;
        Block(0x5c, keep.Select(i => { var b = new Bytes().Add(tex[i], 0, 8); if (kind[i] != 0) return b.U32(0).U32(0).Done(); return b.U32(name[i].Length + 1).U32(Add(new Bytes().Add(name[i]).Add(new byte[1]).Done())).Done(); }).ToList());
        Block(0x7c, Enumerable.Range(0, keep.Max(i => kind[i]) + 1).Select(k => new Bytes().U16(keep.FindIndex(i => kind[i] == k)).Done()).ToList());
        Block(0x94, look.Select(i => new Bytes().U16(Math.Max(0, keep.IndexOf(i))).Done()).ToList());

        var col = Rows(0x48, 40); var own = order.Where(i => (Flags(i) & 0x20) != 0 && Real(i) == i).ToList();
        Func<byte[], bool> hidden = b => {                // invisible in every animation, such as the second pair of arms
            var q = own.Where(i => i < I(b, 32)).Select(i => I(b, 36) + 8 * i).ToList(); return q.Count > 0 && q.All(p => I(d, p) > 0 && Enumerable.Range(0, I(d, p)).All(z => S(d, I(d, p + 4) + 2 * z) == 0));
        };
        var dark = new HashSet<int>(Enumerable.Range(0, col.Count).Where(i => hidden(col[i])));
        // the bodies: one for each limit on bones in a piece
        var U_ = new List<object[]>(); int points = I(d, 0x40);
        foreach (int v in views) {
            byte[] k = beside(v.ToString("00") + ".skin"); Must(k != null, "a .skin file is missing"); int tris = I(k, 12), vertAt = I(k, 8), triAt = I(k, 16), propAt = I(k, 24), subs = I(k, 28), subAt = I(k, 32), units = I(k, 36), unitAt = I(k, 40);
            var good = Enumerable.Range(0, units).Select(i => Part(k, unitAt + i * 24, 24)).Where(u => !dark.Contains(S(u, 8)) && keep.Contains(look[U(u, 16)]) && (item != null || U(k, subAt + U(u, 4) * 48) < 400 || like.Pieces.Contains(U(k, subAt + U(u, 4) * 48)))).ToList();
            var a = new List<int>(); var b = new List<int>(); var c = new Bytes(); var S_ = new Bytes(); var at = new Dictionary<int, int>(); int nv = 0;
            foreach (int i in good.Select(u => U(u, 4)).Distinct().OrderBy(x => x)) {
                int x = subAt + i * 48, v0 = U(k, x + 4), vn = U(k, x + 6), t0 = U(k, x + 8), tn = U(k, x + 10); at[i] = at.Count; Must(U(k, x + 2) == 0 && t0 + tn <= tris && U(k, x + 12) <= 67, "too big for one body");
                S_.Add(k, x, 2).U16(0).U16(nv).U16(vn).U16(b.Count).Add(k, x + 10, 22);
                for (int z = 0; z < tn; ++z) { int f = U(k, triAt + 2 * (t0 + z)); Must(f >= v0 && f < v0 + vn, "corners outside their piece"); b.Add(f - v0 + nv); }
                for (int z = 0; z < vn; ++z) a.Add(U(k, vertAt + 2 * (v0 + z))); c.Add(k, propAt + 4 * v0, 4 * vn); nv += vn;
            }
            Must(b.Count < 65536 && nv < 65536, "too big for one body"); var units_ = new Bytes(); foreach (var u in good) units_.Add(u, 0, 2).U16(0).U16(at[U(u, 4)]).U16(at[U(u, 4)]).Add(u, 8, 16);
            U_.Add(new object[] { a, b, c.Done(), S_.Done(), at.Count, units_.Done(), good.Count });
        }
        var used = U_.SelectMany(u => (List<int>)u[0]).Distinct().OrderBy(x => x).ToList(); var rank = new Dictionary<int, int>(); foreach (int x in used) rank[x] = rank.Count;
        Block(0x44, used.Select(i => Part(d, points + i * 48, 48)).ToList()); var W = new List<byte[]>();
        foreach (var u in U_) {
            var a = new Bytes(); foreach (int x in (List<int>)u[0]) a.U16(rank[x]); var b = new Bytes(); foreach (int x in (List<int>)u[1]) b.U16(x); byte[] c = (byte[])u[2];
            W.Add(new Bytes().U32(((List<int>)u[0]).Count).U32(Add(a.Done())).U32(((List<int>)u[1]).Count).U32(Add(b.Done())).U32(c.Length / 4).U32(Add(c)).U32((int)u[4]).U32(Add((byte[])u[3])).U32((int)u[6]).U32(Add((byte[])u[5])).U32(0).Done());
        }
        Block(0x4c, W); Block(0x54, col.Select(b => new Bytes().Add(Track(b, 0, 12, one3, always: true)).Add(Track(b, 20, 2, full, always: true)).Done()).ToList()); Block(0x64, Rows(0x58, 20).Select(b => Track(b, 0, 2, full, always: true)).ToList());
        Must(I(d, 0x60) == 0 && I(d, 0x108) == 0 && (item != null || I(d, 0x120) == 0 && I(d, 0x128) == 0), "moving textures, lights or particles");
        foreach (var x in new[] { new[] { 0x84, 0x70, 4 }, new[] { 0x8c, 0x78, 2 }, new[] { 0x9c, 0x88, 2 }, new[] { 0xa4, 0x90, 2 }, new[] { 0xac, 0x98, 2 }, new[] { 0xec, 0xd8, 2 }, new[] { 0xf4, 0xe0, 12 }, new[] { 0xfc, 0xe8, 12 }, new[] { 0x12c, 0x118, 2 } }) Block(x[0], Rows(x[1], x[2]));
        o.Position = 0xb4; o.Write(d, 0xa0, 0x38);
        Block(0x104, Rows(0xf0, 40).Select(b => new Bytes().Add(b, 0, 20).Add(Track(b, 20, 1, new byte[] { 1 }, always: true)).Done()).ToList()); Block(0x10c, Rows(0xf8, 2).Take(36).ToList());
        Block(0x114, Rows(0x100, 36).Select(b => new Bytes().Add(b, 0, 24).Add(Track(b, 24, 0, null, ev: true)).Done()).ToList());
        // The 1.12 client takes the first camera for portraits and the second for the whole body, whatever kind they are
        var cams = Rows(0x110, 100).OrderBy(b => (uint)I(b, 0)).ToList();
        if (body != null) cams = cams.Select(b => I(b, 0) != 1 ? b : new Bytes().Add(b, 0, 36).F(body[0], body[1], body[2]).Add(b, 48, 20).F(body[3], body[4], body[5]).Add(b, 80, 20).Done()).ToList();
        if (cams.Count > 1) Block(0x12c, Enumerable.Range(0, cams.Count).Select(i => new Bytes().U16(i).Done()).ToList());
        Block(0x124, cams.Select(b => new Bytes().Add(b, 0, 16).Add(Track(b, 16, 12, zero3)).Add(b, 36, 12).Add(Track(b, 48, 12, zero3)).Add(b, 68, 12).Add(Track(b, 80, 4, new byte[4])).Done()).ToList());
        return o.ToArray();
    }
}

// ---- putting it all in place
static class Installer {
    static readonly Regex Ours = new Regex(@"^((skin|extra)\d\d\.blp|(low|up)\d\d_\d\d\.blp|(pelvis|torso)\.blp)$");
    static byte[] Half(byte[] b) {                        // the same picture without its largest size: this client's skins are 256 x 256
        if (b.Length < 1172 || BitConverter.ToInt32(b, 0) != 0x32504C42) throw new Problem("A picture in the download is damaged.");
        int[] at = new int[16], n = new int[16]; for (int i = 0; i < 16; ++i) { at[i] = BitConverter.ToInt32(b, 20 + 4 * i); n[i] = BitConverter.ToInt32(b, 84 + 4 * i); }
        var head = new byte[1172]; Buffer.BlockCopy(b, 0, head, 0, 1172); Action<int, int> put = (o, v) => Buffer.BlockCopy(BitConverter.GetBytes(v), 0, head, o, 4);
        put(12, BitConverter.ToInt32(b, 12) / 2); put(16, BitConverter.ToInt32(b, 16) / 2); var rest = new Bytes(); int now = 1172;
        for (int i = 1; i < 16; ++i) { bool there = n[i] != 0 && at[i] != 0; put(20 + 4 * (i - 1), there ? now : 0); put(84 + 4 * (i - 1), at[i] != 0 ? n[i] : 0); if (there) { rest.Add(b, at[i], n[i]); now += n[i]; } }
        put(80, 0); put(144, 0); return new Bytes().Add(head).Add(rest.Done()).Done();
    }
    // game: the folder with WoW.exe. step: 0-100 and what is being done
    public static string Run(string from, string game, Action<int, string> step) {
        if (!File.Exists(Path.Combine(game, "WoW.exe"))) throw new Problem("There is no WoW.exe in " + game);
        var likes = new List<Like>(); var helmets = new List<string[]>(); var missing = new HashSet<string>();
        using (var r = new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("client.txt"))) for (string l; (l = r.ReadLine()) != null; ) {
            if (l.StartsWith("like ")) likes.Add(new Like(l.Substring(5))); else if (l.StartsWith("helmet ")) helmets.Add(l.Substring(7).Split(' ')); else if (l.StartsWith("missing ")) missing.Add(l.Substring(8));
        }
        var made = new Dictionary<string, byte[]>(); int voices = 0, caps = 0; var counts = new int[2];      // everything is made first, then written: a bad download changes nothing
        int at0 = from == "web" ? 60 : 0; Action<int, string> all = step; step = (n, s) => all(at0 + n * (100 - at0) / 100, s);
        all(0, "Opening the download...");
        using (Source src = from == "web" ? new WebSource(all) : Source.Open(from)) {
            byte[] t = src.Need("DBFilesClient/CharSections.dbc"); int rows = BitConverter.ToInt32(t, 4), size = BitConverter.ToInt32(t, 12), names = 20 + rows * size;
            for (int s = 0; s < 2; ++s) {
                string sex = s == 0 ? "male" : "female", w = "worgen" + sex, dir = "character/worgen/" + sex + "/", to = "worgen\\" + sex + "\\"; step(5 + s * 35, "Making the " + sex + " worgen...");
                Func<string, string, bool, bool> put = (f, n, small) => { byte[] b = src.Get(dir + f); if (b == null) return false; made[to + n] = small ? Half(b) : b; return true; };
                // Which furs there are, and the faces made for each: the table beside them knows. Other files lie about from older versions of the model
                var furs = new HashSet<int>(); var faces = new List<string[]>();
                for (int i = 0; i < rows; ++i) {
                    Func<int, int> c = k => BitConverter.ToInt32(t, 20 + i * size + 4 * k); if (c(1) != 12 || c(2) != s) continue;
                    if (c(3) == 0) furs.Add(c(9)); if (c(3) != 1) continue;
                    int a = names + c(4), e = a; while (t[e] != 0) ++e; Match m = Regex.Match(Encoding.ASCII.GetString(t, a, e - a).ToLowerInvariant(), @"facelower(\d\d)_(\d\d)\.blp$"); if (m.Success) faces.Add(new[] { m.Groups[1].Value, m.Groups[2].Value });
                }
                int n_ = 0; for (; furs.Contains(n_) && put(w + "skin00_" + n_.ToString("00") + ".blp", "skin" + n_.ToString("00") + ".blp", true); ++n_) put(w + "skin00_" + n_.ToString("00") + "_extra.blp", "extra" + n_.ToString("00") + ".blp", false);
                counts[s] = n_; if (n_ == 0) throw new Problem("There are no furs for the " + sex + " worgen in this download.");
                foreach (var f in faces) {
                    string v = f[0] + "_" + f[1] + ".blp"; if (int.Parse(f[1]) >= n_ || !src.Files.ContainsKey(dir + w + "facelower" + v) || !src.Files.ContainsKey(dir + w + "faceupper" + v)) continue;
                    put(w + "facelower" + v, "low" + v, true); put(w + "faceupper" + v, "up" + v, true);
                }
                put(w + "nakedpelvisskin_regular.blp", "pelvis.blp", true); put(w + "nakedtorsoskin_regular.blp", "torso.blp", true); step(15 + s * 35, "Making the " + sex + " worgen...");
                made["models\\Worgen_" + (s == 0 ? "M" : "F") + ".m2"] = Model.Convert(src.Need(dir + w + ".m2"), x => src.Get(dir + w + x), likes[s], new[] { 1, 2, 3 }, null, s == 0 ? new[] { 5.4f, .03f, 1.1f, .4f, 0, 1.1f } : new[] { 4.6f, .03f, 1.15f, 0, 0, 1.15f });
                string talk = "sound/character/pcworgen" + sex;
                foreach (string f in src.In(talk)) { Match m = Regex.Match(f, @"^vo_pcworgen(?:fem|m)ale_(\w+?)(\d\d)\.ogg$"); if (m.Success) { made[to + m.Groups[1].Value.Replace("yourwelcome", "yourewelcome") + m.Groups[2].Value + ".ogg"] = src.Get(talk + "/" + f); ++voices; } }
            }
            step(75, "Making the helmets...");
            foreach (var h in helmets) foreach (string x in new[] { "_wom", "_wof" }) {
                string p = "item/objectcomponents/head/" + h[1] + x; byte[] b = src.Get(p + ".m2"); if (b == null) continue;
                try { b = Model.Convert(b, e => src.Get(p + e), likes[int.Parse(h[2])], new[] { 0 }, n => !missing.Contains(n.ToLowerInvariant()), null); } catch (Exception e) { if (e is OutOfMemoryException) throw; b = null; }      // a helmet that can't be made: the game's own one is shown
                if (b != null) { made["worgen\\helmets\\" + h[0] + x + ".m2"] = b; ++caps; }
            }
            if (src is WebSource) ((WebSource)src).Finished();
        }
        step(90, "Writing the files..."); string root = Path.Combine(game, "Interface\\AddOns\\OwOTails\\");
        foreach (string s in new[] { "male", "female" }) { Directory.CreateDirectory(root + "worgen\\" + s); foreach (string f in Directory.GetFiles(root + "worgen\\" + s)) if (Ours.IsMatch(Path.GetFileName(f).ToLowerInvariant())) File.Delete(f); }
        Directory.CreateDirectory(root + "worgen\\helmets"); Directory.CreateDirectory(root + "models"); foreach (var f in made) if (!f.Key.EndsWith(".ogg") || !File.Exists(root + f.Key)) File.WriteAllBytes(root + f.Key, f.Value);      // voice lines of your own stay
        step(100, "Done"); return string.Format("{0} furs for her, {1} for him, {2} helmets and {3} voice lines.", counts[1], counts[0], caps, voices);
    }
}

class Window : Form {
    const string Page = "https://github.com/heyitsbench/mod-worgoblin";
    readonly TextBox zip = new TextBox(), game = new TextBox(); readonly Button go = new Button(); readonly ProgressBar bar = new ProgressBar(); readonly Label say = new Label();
    static string Game(string start) { for (var d = new DirectoryInfo(start); d != null; d = d.Parent) if (File.Exists(Path.Combine(d.FullName, "WoW.exe"))) return d.FullName; return ""; }
    readonly RadioButton web = new RadioButton(), own = new RadioButton();
    static string Newest() { try { return new DirectoryInfo(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.UserProfile), "Downloads")).GetFiles("mod-worgoblin*.zip").OrderByDescending(f => f.LastWriteTime).Select(f => f.FullName).FirstOrDefault() ?? ""; } catch (Exception) { return ""; } }
    Label Line(string s, int y, bool bold) { var l = new Label { Text = s, Left = 16, Top = y, Width = 508, Height = 20, Font = bold ? new Font(Font, FontStyle.Bold) : Font }; Controls.Add(l); return l; }
    Button Button_(string s, int x, int y, int w, EventHandler click) { var b = new Button { Text = s, Left = x, Top = y, Width = w, Height = 26 }; b.Click += click; Controls.Add(b); return b; }
    public Window(string from, string to) {
        Text = "OwO Tails: Cataclysm worgen"; ClientSize = new Size(540, 330); FormBorderStyle = FormBorderStyle.FixedDialog; MaximizeBox = false; StartPosition = FormStartPosition.CenterScreen; Font = SystemFonts.MessageBoxFont; AllowDrop = true;
        Text_("1. Your game folder, the one with WoW.exe", 14); game.SetBounds(16, 38, 404, 24); Controls.Add(game); game.Text = to ?? Game(Application.StartupPath);
        Button_("Browse...", 428, 36, 96, (s, e) => { using (var d = new FolderBrowserDialog { Description = "The folder with WoW.exe" }) if (d.ShowDialog(this) == DialogResult.OK) game.Text = d.SelectedPath; });
        Text_("2. Where the worgen comes from", 78); web.Text = "Download it (about " + Size_() + " MB, from the project mod-worgoblin on GitHub)"; web.SetBounds(18, 100, 420, 24); Controls.Add(web); own.Text = "I have that project as a zip already:"; own.SetBounds(18, 126, 420, 24); Controls.Add(own);
        Button_("Look at it", 440, 98, 84, (s, e) => { try { System.Diagnostics.Process.Start(Page); } catch (Exception) { MessageBox.Show(this, Page, "The project"); } });
        zip.SetBounds(36, 154, 384, 24); Controls.Add(zip); zip.Text = from != null && from != "web" ? from : Newest(); zip.TextChanged += (s, e) => own.Checked = true; (from != null && from != "web" ? own : web).Checked = true;
        Button_("Browse...", 428, 152, 96, (s, e) => { using (var d = new OpenFileDialog { Filter = "Zip files|*.zip|All files|*.*" }) if (d.ShowDialog(this) == DialogResult.OK) { zip.Text = d.FileName; own.Checked = true; } });
        go.Text = "Install"; go.SetBounds(16, 200, 150, 34); go.Click += (s, e) => Start(); Controls.Add(go); bar.SetBounds(178, 206, 346, 22); Controls.Add(bar);
        say.SetBounds(16, 248, 508, 66); say.Text = "Close the game first."; Controls.Add(say);
        DragEnter += (s, e) => { if (e.Data.GetDataPresent(DataFormats.FileDrop)) e.Effect = DragDropEffects.Copy; }; DragDrop += (s, e) => zip.Text = ((string[])e.Data.GetData(DataFormats.FileDrop))[0];
    }
    static long Size_() { long n = 0; using (var r = new StreamReader(Assembly.GetExecutingAssembly().GetManifestResourceStream("files.txt"))) { r.ReadLine(); for (string l; (l = r.ReadLine()) != null; ) n += long.Parse(l.Split(' ')[1]); } return n / 1000000; }
    void Text_(string s, int y) { Line(s, y, true); }
    void Start() {
        string a = web.Checked ? "web" : zip.Text.Trim(), b = game.Text.Trim(); if (a == "") { say.Text = "Choose the zip first (step 2)."; return; } if (b == "") { say.Text = "Choose your game folder first (step 1)."; return; }
        go.Enabled = false;
        new Thread(() => {
            string end; try { end = "Done: " + Installer.Run(a, b, (n, s) => BeginInvoke((Action)(() => { bar.Value = n; say.Text = s; }))) + "\nStart the game, type /tails and open the Worgen tab. You can delete this program."; }
            catch (Problem p) { end = p.Message; } catch (UnauthorizedAccessException) { end = "Windows doesn't let me write there. Close the game, or start this program as administrator."; } catch (IOException p) { end = p.Message + "\nIs the game still running? Close it and try again."; } catch (Exception p) { end = "That didn't work: " + p.Message; }
            BeginInvoke((Action)(() => { say.Text = end; go.Enabled = true; if (!end.StartsWith("Done")) bar.Value = 0; }));
        }) { IsBackground = true }.Start();
    }
    [STAThread] static int Main(string[] a) {
        if (a.Length >= 3 && a[0] == "/quiet") {
            string end; int code = 0; try { end = Installer.Run(a[1], a[2], (n, s) => { }); } catch (Exception p) { end = p is Problem ? p.Message : p.ToString(); code = 1; }
            if (a.Length > 3) File.WriteAllText(a[3], end); return code;
        }
        Application.EnableVisualStyles(); Application.Run(new Window(a.Length > 0 ? a[0] : null, a.Length > 1 ? a[1] : null)); return 0;
    }
}
