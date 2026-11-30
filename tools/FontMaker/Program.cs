using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.IO;

// The lettering of Oxide's window, drawn here: OxidePanel.ttf, a square grotesque of one stroke width, after the white
// technical lettering of the early eighties on the instrument's black panel. Taken from Polaris's FontMaker (there from
// Expanse's and Lyserginum's): the same pen, new letters.
// Glyphs.cs holds the letters' axes, Pen.cs the pen that turns an axis into an outline, TrueType.cs writes the file.
// Build:  csc /out:tools\FontMaker\bin\FontMaker.exe tools\FontMaker\*.cs
// Usage:  FontMaker.exe <output folder>   -> OxidePanel.ttf and preview.png there
namespace OxideFonts
{
    static class Program
    {
        static int Main (string[] args)
        {
            var folder = args.Length > 0 ? args[0] : Directory.GetCurrentDirectory();
            Directory.CreateDirectory (folder);

            var font = new TrueType { Family = "Oxide Panel", Style = "Regular", Ascent = 900, Descent = 220, CapHeight = 700 };
            font.Glyphs.Add (NotDef (520, 700));
            foreach (var g in Glyphs.All())
            {
                var outline = new TrueType.Outline { Advance = g.Advance };
                foreach (var stroke in g.Strokes)
                    Pen.Draw (stroke, outline.Contours);
                font.CharToGlyph[g.Char] = font.Glyphs.Count;
                font.Glyphs.Add (outline);
            }
            var file = Path.Combine (folder, "OxidePanel.ttf");
            File.WriteAllBytes (file, font.Build());
            Console.WriteLine ("written " + file + " (" + font.Glyphs.Count + " glyphs)");

            Preview (file, Path.Combine (folder, "preview.png"));
            return 0;
        }

        // .notdef: an empty box
        static TrueType.Outline NotDef (int advance, int height)
        {
            var o = new TrueType.Outline { Advance = advance };
            int x0 = 60, x1 = advance - 60, y0 = 0, y1 = height, t = 60;
            o.Contours.Add (new List<int[]> { new[] { x0, y0 }, new[] { x0, y1 }, new[] { x1, y1 }, new[] { x1, y0 } });
            o.Contours.Add (new List<int[]> { new[] { x0 + t, y0 + t }, new[] { x1 - t, y0 + t }, new[] { x1 - t, y1 - t }, new[] { x0 + t, y1 - t } });
            return o;
        }

        // The lettering in the sizes the panel uses, white on the black panel
        static void Preview (string fontFile, string image)
        {
            var fonts = new PrivateFontCollection();
            fonts.AddFontFile (fontFile);
            using (var bmp = new Bitmap (1400, 640))
            using (var g = Graphics.FromImage (bmp))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.TextRenderingHint = TextRenderingHint.AntiAlias;
                // white print on the black panel, as the instrument has it
                g.Clear (Color.FromArgb (0x11, 0x11, 0x12));
                using (var big = new Font (fonts.Families[0], 60f, FontStyle.Regular, GraphicsUnit.Pixel))
                using (var mid = new Font (fonts.Families[0], 24f, FontStyle.Regular, GraphicsUnit.Pixel))
                using (var small = new Font (fonts.Families[0], 12f, FontStyle.Regular, GraphicsUnit.Pixel))
                using (var name = new SolidBrush (Color.FromArgb (0xe2, 0x43, 0x2f)))
                using (var ink = new SolidBrush (Color.FromArgb (0xec, 0xea, 0xe4)))
                {
                    g.DrawString ("OXIDE", big, name, 24, 16);
                    g.DrawString ("ABCDEFGHIJKLMNOPQRSTUVWXYZ", big, ink, 24, 96);
                    g.DrawString ("abcdefghijklmnopqrstuvwxyz", big, ink, 24, 176);
                    g.DrawString ("0123456789 .,:;'\"!?-+/\\%()[]", big, ink, 24, 256);
                    g.DrawString ("<>=_*#$&@^|~`", big, ink, 24, 336);
                    g.DrawString ("OSCILLATORS  SEMITONE  GLIDE  MIX  LFO  OCTAVE  WHEELS  FILTER  ENVELOPES", mid, ink, 24, 430);
                    g.DrawString ("Natural minor  Harmonic minor  4 bars  1/16  Phrygian dominant  C# D# F# G# A#", mid, ink, 24, 474);
                    g.DrawString ("OCT SHIFT  DETUNE  TRANSPOSE  INTERVAL  FINE TUNE  OSC BAL  NOISE BAL  FILTER DRIVE  SEPARATION  Q  RPT1&2  SEQ (RESET)",
                                  small, ink, 24, 530);
                    g.DrawString ("SYNTH  ARP  PRESETS  SAVE AS  INIT  GENERATE  The quick brown fox jumps over the lazy dog  MONOPHONIC SYNTHESIZER",
                                  small, ink, 24, 560);
                }
                bmp.Save (image, System.Drawing.Imaging.ImageFormat.Png);
            }
        }
    }
}
