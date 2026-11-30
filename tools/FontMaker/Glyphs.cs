using System.Collections.Generic;

// Every letter of Oxide Panel, as the axes the pen follows (Pen.cs). A square grotesque of one stroke width, after the
// technical lettering of the early eighties: the bowls are rectangles with rounded corners, the capitals wide, C, G, S
// and the like end in level terminals, A is an arch with its bar; diagonals are cut level at the lines they stand on.
// Metrics: capitals 700 high, small letters 500, ascenders 730, descenders -190. An axis runs in the middle of its
// stroke, so a bar on the baseline has its axis at y = 45 and a bar under the cap line at y = 655.
namespace OxideFonts
{
    class Glyph
    {
        public char Char;
        public int Advance;
        public readonly List<Stroke> Strokes = new List<Stroke>();
    }

    static class Glyphs
    {
        const double H = Pen.Width / 2;             // half the nib
        const double Cap = 700, X = 500, Asc = 730, Desc = -190;
        const double L = 64 + H;                    // the left stem's axis: 64 of side bearing and half the nib
        const double T = Cap - H, B = H, M = 350;   // axes of the top bar, the bottom bar, the middle bar
        const double TX = X - H;                    // the top bar of a small letter
        const double TA = Asc - H, BD = Desc + H;   // the bar under the ascender line, over the descender line
        const double R = 110, RO = 140, RS = 90;    // corner radii: capitals, the round capitals (O, C, D ...), small letters

        // An open stroke through x, y, radius triples
        static Stroke O (params double[] v) { return Make (v, false, false); }
        // A closed one
        static Stroke C (params double[] v) { return Make (v, true, false); }
        // An open one with ends square to it (signs)
        static Stroke Q (params double[] v) { return Make (v, false, true); }

        static Stroke Make (double[] v, bool closed, bool square)
        {
            var s = new Stroke { Closed = closed, SquareEnds = square };
            for (int i = 0; i + 2 < v.Length; i += 3)
                s.Points.Add (new[] { v[i], v[i + 1], v[i + 2] });
            return s;
        }

        // A glyph whose right stem's axis is at r: the advance leaves the same room on both sides
        static Glyph G (char c, double r, params Stroke[] strokes)
        {
            var g = new Glyph { Char = c, Advance = (int) (r + L) };
            g.Strokes.AddRange (strokes);
            return g;
        }

        // A glyph with its advance given outright
        static Glyph A (char c, int advance, params Stroke[] strokes)
        {
            var g = new Glyph { Char = c, Advance = advance };
            g.Strokes.AddRange (strokes);
            return g;
        }

        public static IEnumerable<Glyph> All()
        {
            double r, m;
            const int narrow = (int) (2 * L);       // I, l, the dot signs

            // ---- capitals
            r = 575;
            yield return G ('A', r, O (L, 0, 0, L, T, R, r, T, R, r, 0, 0), O (L, 300, 0, r, 300, 0));
            r = 555;
            yield return G ('B', r, C (L, M, 0, L, T, 0, r - 30, T, R, r - 30, M, R), C (L, B, 0, L, M, 0, r, M, R, r, B, R));
            r = 565;
            yield return G ('C', r, O (r, T, 0, L, T, RO, L, B, RO, r, B, 0));
            r = 575;
            yield return G ('D', r, C (L, B, 0, L, T, 0, r, T, RO, r, B, RO));
            r = 525;
            yield return G ('E', r, O (r, T, 0, L, T, 0, L, B, 0, r, B, 0), O (L, M, 0, r - 40, M, 0));
            r = 515;
            yield return G ('F', r, O (r, T, 0, L, T, 0, L, 0, 0), O (L, M, 0, r - 40, M, 0));
            r = 575;
            yield return G ('G', r, O (r, T, 0, L, T, RO, L, B, RO, r, B, RO, r, 320, 0, 365, 320, 0));
            yield return G ('H', r, O (L, 0, 0, L, Cap, 0), O (r, 0, 0, r, Cap, 0), O (L, M, 0, r, M, 0));
            yield return A ('I', narrow, O (L, 0, 0, L, Cap, 0));
            r = 505;
            yield return G ('J', r, O (r, Cap, 0, r, B, R, L, B, R, L, 230, 0));
            r = 555;
            yield return G ('K', r, O (L, 0, 0, L, Cap, 0), O (r + 6, Cap, 0, L + 20, 330, 0), O (262, 420, 0, r + 16, 0, 0));
            r = 495;
            yield return G ('L', r, O (L, Cap, 0, L, B, 0, r, B, 0));
            r = 685; m = (L + r) / 2;
            yield return G ('M', r, O (L, 0, 0, L, 690, 0, m, 250, 0, r, 690, 0, r, 0, 0));
            r = 585;
            yield return G ('N', r, O (L, 0, 0, L, 690, 0, r, 10, 0, r, Cap, 0));
            r = 595;
            yield return G ('O', r, C (L, B, RO, L, T, RO, r, T, RO, r, B, RO));
            r = 555;
            yield return G ('P', r, O (L, 0, 0, L, T, 0, r, T, R, r, 300, R, L, 300, 0));
            r = 595;
            yield return G ('Q', r, C (L, B, RO, L, T, RO, r, T, RO, r, B, RO), O (r - 140, 150, 0, r + 50, -60, 0));
            r = 555;
            yield return G ('R', r, O (L, 0, 0, L, T, 0, r, T, R, r, 320, R, L, 320, 0), O (330, 320, 0, r + 12, 0, 0));
            r = 545;
            yield return G ('S', r, O (r, T, 0, L, T, R, L, M, R, r, M, R, r, B, R, L, B, 0));
            yield return A ('T', 585, O (40, T, 0, 545, T, 0), O (292.5, 0, 0, 292.5, T, 0));
            r = 585;
            yield return G ('U', r, O (L, Cap, 0, L, B, RO, r, B, RO, r, Cap, 0));
            r = 575; m = (L + r) / 2;
            yield return G ('V', r, O (L - 20, Cap, 0, m, 10, 0, r + 20, Cap, 0));
            r = 810;
            yield return G ('W', r, O (L - 20, Cap, 0, 280, 10, 0, (L + r) / 2, 560, 0, L + r - 280, 10, 0, r + 20, Cap, 0));
            r = 555;
            yield return G ('X', r, O (L - 10, Cap, 0, r + 10, 0, 0), O (r + 10, Cap, 0, L - 10, 0, 0));
            r = 565; m = (L + r) / 2;
            yield return G ('Y', r, O (L - 20, Cap, 0, m, 330, 0, r + 20, Cap, 0), O (m, 0, 0, m, 340, 0));
            r = 535;
            yield return G ('Z', r, O (L - 10, T, 0, r, T, 0, L, B, 0, r + 10, B, 0));

            // ---- small letters
            r = 460;
            yield return G ('a', r, O (L, TX, 0, r, TX, RS, r, 0, 0), C (L, B, RS, L, 270, RS, r, 270, 0, r, B, 0));
            r = 470;
            yield return G ('b', r, O (L, 0, 0, L, Asc, 0), C (L, B, 0, L, TX, 0, r, TX, RS, r, B, RS));
            r = 440;
            yield return G ('c', r, O (r, TX, 0, L, TX, RS, L, B, RS, r, B, 0));
            r = 470;
            yield return G ('d', r, O (r, 0, 0, r, Asc, 0), C (L, B, RS, L, TX, RS, r, TX, 0, r, B, 0));
            yield return G ('e', r, O (L, 255, 0, r, 255, 0, r, TX, RS, L, TX, RS, L, B, RS, r, B, 0));
            yield return A ('f', 360, O (175, 0, 0, 175, TA, RS, 340, TA, 0), O (60, TX, 0, 330, TX, 0));
            yield return G ('g', r, C (L, B, RS, L, TX, RS, r, TX, 0, r, B, 0), O (r, X, 0, r, BD, RS, L, BD, 0));
            yield return G ('h', r, O (L, 0, 0, L, Asc, 0), O (L, TX, 0, r, TX, RS, r, 0, 0));
            yield return A ('i', narrow, O (L, 0, 0, L, X, 0), O (L, 600, 0, L, Cap, 0));
            yield return A ('j', 260, O (150, X, 0, 150, BD, RS, 10, BD, 0), O (150, 600, 0, 150, Cap, 0));
            r = 450;
            yield return G ('k', r, O (L, 0, 0, L, Asc, 0), O (r + 6, X, 0, L + 20, 220, 0), O (245, 290, 0, r + 16, 0, 0));
            yield return A ('l', narrow, O (L, 0, 0, L, Asc, 0));
            r = 740; m = (L + r) / 2;
            yield return G ('m', r, O (L, 0, 0, L, X, 0), O (L, TX, 0, m, TX, RS, m, 0, 0), O (m, TX, 0, r, TX, RS, r, 0, 0));
            r = 470;
            yield return G ('n', r, O (L, 0, 0, L, X, 0), O (L, TX, 0, r, TX, RS, r, 0, 0));
            yield return G ('o', r, C (L, B, RS, L, TX, RS, r, TX, RS, r, B, RS));
            yield return G ('p', r, O (L, Desc, 0, L, X, 0), C (L, B, 0, L, TX, 0, r, TX, RS, r, B, RS));
            yield return G ('q', r, O (r, Desc, 0, r, X, 0), C (L, B, RS, L, TX, RS, r, TX, 0, r, B, 0));
            yield return A ('r', 400, O (L, 0, 0, L, TX, RS, 360, TX, 0));
            r = 440;
            yield return G ('s', r, O (r, TX, 0, L, TX, RS, L, 250, RS, r, 250, RS, r, B, RS, L, B, 0));
            yield return A ('t', 360, O (175, 650, 0, 175, B, RS, 340, B, 0), O (60, TX, 0, 330, TX, 0));
            r = 470;
            yield return G ('u', r, O (L, X, 0, L, B, RS, r, B, 0), O (r, 0, 0, r, X, 0));
            r = 450; m = (L + r) / 2;
            yield return G ('v', r, O (L - 20, X, 0, m, 8, 0, r + 20, X, 0));
            r = 690;
            yield return G ('w', r, O (L - 20, X, 0, 235, 8, 0, (L + r) / 2, 400, 0, L + r - 235, 8, 0, r + 20, X, 0));
            r = 440;
            yield return G ('x', r, O (L - 10, X, 0, r + 10, 0, 0), O (r + 10, X, 0, L - 10, 0, 0));
            r = 450;
            yield return G ('y', r, O (L - 20, X, 0, 284, 40, 0), O (r + 20, X, 0, 182, Desc, 0));
            r = 430;
            yield return G ('z', r, O (L - 6, TX, 0, r, TX, 0, L, B, 0, r + 10, B, 0));

            // ---- figures: all the same width
            r = 490;
            yield return G ('0', r, C (L, B, R, L, T, R, r, T, R, r, B, R));
            yield return G ('1', r, O (165, 560, 0, 320, 690, 0, 320, 0, 0));
            yield return G ('2', r, O (L, T, 0, r, T, R, r, M, R, L, M, R, L, B, 0, r, B, 0));
            yield return G ('3', r, O (L, T, 0, r, T, R, r, B, R, L, B, 0), O (220, M, 0, r, M, 0));
            yield return G ('4', r, O (390, 690, 0, L - 6, 220, 0, r + 36, 220, 0), O (390, 0, 0, 390, Cap, 0));
            yield return G ('5', r, O (r, T, 0, L, T, 0, L, 390, 0, r, 390, R, r, B, R, L, B, 0));
            yield return G ('6', r, O (r, T, 0, L, T, R, L, B, R, r, B, R, r, 390, R, L, 390, 0));
            yield return G ('7', r, O (L, T, 0, r, T, 0, 250, 0, 0));
            yield return G ('8', r, C (L + 14, M, R - 20, L + 14, T, R - 20, r - 14, T, R - 20, r - 14, M, R - 20),
                                    C (L, B, R, L, M, R, r, M, R, r, B, R));
            yield return G ('9', r, O (L, B, 0, r, B, R, r, T, R, L, T, R, L, 310, R, r, 310, 0));

            // ---- signs
            yield return A (' ', 260);
            yield return A ('.', narrow, O (L, 0, 0, L, 100, 0));
            yield return A (',', narrow, O (L, 100, 0, L, 10, 0, L - 50, -110, 0));
            yield return A (':', narrow, O (L, 0, 0, L, 100, 0), O (L, 400, 0, L, X, 0));
            yield return A (';', narrow, O (L, 100, 0, L, 10, 0, L - 50, -110, 0), O (L, 400, 0, L, X, 0));
            yield return A ('\'', 200, O (100, 480, 0, 100, Cap, 0));
            yield return A ('"', 360, O (100, 480, 0, 100, Cap, 0), O (260, 480, 0, 260, Cap, 0));
            yield return A ('`', 320, Q (90, 720, 0, 220, 590, 0));
            yield return A ('!', narrow, O (L, 230, 0, L, Cap, 0), O (L, 0, 0, L, 100, 0));
            r = 460;
            yield return G ('?', r, O (L, T, 0, r, T, R, r, 390, R, 285, 390, 60, 285, 240, 0), O (285, 0, 0, 285, 100, 0));
            yield return A ('-', 380, O (60, 270, 0, 320, 270, 0));
            yield return A ('+', 540, O (70, 300, 0, 470, 300, 0), O (270, 100, 0, 270, 500, 0));
            yield return A ('/', 340, O (300, 720, 0, 40, -20, 0));
            yield return A ('\\', 340, O (40, 720, 0, 300, -20, 0));
            yield return A ('%', 780, C (106, 420, 40, 106, 655, 40, 300, 655, 40, 300, 420, 40),
                                     C (480, 45, 40, 480, 280, 40, 674, 280, 40, 674, 45, 40), O (600, 710, 0, 180, -10, 0));
            yield return A ('(', 300, O (250, 745, 0, 130, 745, 80, 130, -145, 80, 250, -145, 0));
            yield return A (')', 300, O (50, 745, 0, 170, 745, 80, 170, -145, 80, 50, -145, 0));
            yield return A ('[', 300, O (250, 700, 0, L, 700, 0, L, -145, 0, 250, -145, 0));
            yield return A (']', 300, O (50, 700, 0, 190, 700, 0, 190, -145, 0, 50, -145, 0));
            yield return A ('<', 540, Q (450, 520, 0, 90, 300, 0, 450, 80, 0));
            yield return A ('>', 540, Q (90, 520, 0, 450, 300, 0, 90, 80, 0));
            yield return A ('=', 540, O (70, 390, 0, 470, 390, 0), O (70, 210, 0, 470, 210, 0));
            yield return A ('_', 560, O (0, -110, 0, 560, -110, 0));
            yield return A ('*', 440, Q (220, 410, 0, 220, 670, 0), Q (107, 475, 0, 333, 605, 0), Q (107, 605, 0, 333, 475, 0));
            yield return A ('#', 640, O (240, Cap, 0, 190, 0, 0), O (450, Cap, 0, 400, 0, 0), O (60, 470, 0, 590, 470, 0), O (40, 230, 0, 570, 230, 0));
            r = 545;
            yield return G ('$', r, O (r, 610, 0, L, 610, R, L, M, R, r, M, R, r, 90, R, L, 90, 0), O (327, -70, 0, 327, 770, 0));
            yield return A ('&', 660, O (580, 0, 0, 190, 470, 0, 190, T, 90, 420, T, 90, 420, 470, 0, L, 210, 0, L, B, 110, 450, B, 110, 580, 300, 0));
            yield return A ('@', 900, O (680, -30, 0, L, -30, 140, L, 690, 140, 790, 690, 140, 790, 150, 80, 600, 150, 0),
                                     C (340, 150, 70, 340, 470, 70, 600, 470, 0, 600, 150, 0));
            yield return A ('^', 500, Q (90, 420, 0, 250, 690, 0, 410, 420, 0));
            yield return A ('|', narrow, O (L, Desc, 0, L, Asc, 0));
            yield return A ('~', 500, O (70, 250, 0, 70, 340, 50, 250, 340, 50, 250, 250, 50, 430, 250, 50, 430, 340, 0));
            yield return A ('°', 420, C (116, 470, 50, 116, 655, 50, 300, 655, 50, 300, 470, 50));
            yield return A ('×', 560, Q (120, 130, 0, 440, 450, 0), Q (120, 450, 0, 440, 130, 0));
            r = 470;
            yield return G ('µ', r, O (L, Desc, 0, L, X, 0), O (L, B, 0, r, B, 0), O (r, 0, 0, r, X, 0));
            yield return A ('±', 540, O (70, 380, 0, 470, 380, 0), O (270, 200, 0, 270, 560, 0), O (70, 60, 0, 470, 60, 0));
            yield return A ('·', narrow, O (L, 250, 0, L, 350, 0));
        }
    }
}
