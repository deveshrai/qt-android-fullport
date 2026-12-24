// Pop art from a picture: the subject's tones cut into 2–5 bands (each an equal share of
// its pixels, measured against their surroundings), in one of six palettes.
#pragma once

#include <QColor>
#include <QImage>
#include <QList>
#include <QRect>

#include <vector>

namespace Pop {

struct Palette
{
    const char *name;
    QRgb background;
    QRgb tones[5]; // darkest first
};
extern const Palette Palettes[6];

// The colour of each tone, darkest first, for 2–5 tones.
QList<QColor> toneColors(const Palette &p, int tones);

// A picture cut into tones: 0 outside the subject, 1 (darkest) … tones (lightest).
struct Levels
{
    int width = 0, height = 0, tones = 0;
    std::vector<uchar> data;
    uchar at(int x, int y) const { return data[size_t(y) * width + x]; }
};

struct Settings
{
    int tones = 4;
    double sensitivity = 0.5; // where the subject starts in the mask, 0–1
    bool wholePicture = false;
    int smoothing = 2;
    int size = 640; // the longer side of the result
};

// The subject's bounds in the mask, with a margin; the whole mask when nothing is above the cut.
QRect subjectBox(const QImage &mask, int cut, double margin);

Levels posterize(const QImage &picture, const QImage &mask, const Settings &s);

// The threshold that best splits the mask in two (Otsu's method), 0–1.
double autoSensitivity(const QImage &mask);

} // namespace Pop
