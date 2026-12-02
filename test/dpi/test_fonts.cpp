#include "../../src/wxm/dpi.h"
#include <wx/app.h>
#include <wx/dcclient.h>
#include <wx/dcmemory.h>
#include <wx/fontutil.h>
#include <wx/frame.h>
#include <wx/image.h>
#include <iostream>
#include <stdexcept>

class FontTestApp : public wxApp
{
public:
    virtual bool OnInit() override { return true; }
};

wxIMPLEMENT_APP_NO_MAIN(FontTestApp);

class FontTestWindow : public wxFrame
{
public:
    FontTestWindow() : wxFrame(nullptr, wxID_ANY, "Font DPI regression"), m_dpi(96) {}
    virtual wxSize GetDPI() const override { return wxSize(m_dpi, m_dpi); }
    void SetTestDPI(int dpi) { m_dpi = dpi; }
private:
    int m_dpi;
};

static void CheckFonts()
{
    FontTestWindow window;
    const int dpis[] = { 96, 144, 192, 288, 96 };
    int baseInkHeight[4] = {};
    for (size_t i = 0; i < sizeof(dpis) / sizeof(dpis[0]); ++i)
    {
        window.SetTestDPI(dpis[i]);
        for (int style = 0; style < 4; ++style)
        {
            wxFont* cached = wxTheFontList->FindOrCreateFont(12, wxFONTFAMILY_DEFAULT,
                style & 1 ? wxFONTSTYLE_ITALIC : wxFONTSTYLE_NORMAL,
                style & 2 ? wxFONTWEIGHT_BOLD : wxFONTWEIGHT_NORMAL,
                style == 3, "Consolas");
            const wxString original = cached->GetNativeFontInfoDesc();
            wxClientDC reference(&window);
            reference.SetFont(*cached);

            wxBitmap bitmap(800, 160);
            wxm::SetBitmapDPI(bitmap, window);
            wxMemoryDC buffered(bitmap);
            buffered.SetFont(*cached);
            if (bitmap.GetSize() != wxSize(800, 160) || buffered.GetSize() != bitmap.GetSize())
                throw std::runtime_error("DPI metadata changed physical buffer dimensions");
            if (buffered.GetPPI() != window.GetDPI())
                throw std::runtime_error("Buffer DPI does not match the editor window");

            LOGFONTW selected = {};
            HGDIOBJ nativeFont = ::GetCurrentObject((HDC)buffered.GetHDC(), OBJ_FONT);
            if (!::GetObjectW(nativeFont, sizeof(selected), &selected))
                throw std::runtime_error("Cannot inspect the selected drawing font");
            const int expectedHeight = -::MulDiv(12, dpis[i], 72);
            if (selected.lfHeight != expectedHeight)
            {
                std::cerr << "DPI " << window.GetDPI().y << ", style " << style
                          << ": expected " << expectedHeight << ", selected " << selected.lfHeight
                          << '\n';
                throw std::runtime_error("Buffered font has the wrong pixel height");
            }

            const wxSize windowExtent = reference.GetTextExtent("HgMW_012345");
            const wxSize bufferedExtent = buffered.GetTextExtent("HgMW_012345");
            if (windowExtent != bufferedExtent)
                throw std::runtime_error("Buffered drawing and window measurements disagree");
            if (buffered.GetFont().GetPointSize() != 12 || cached->GetNativeFontInfoDesc() != original)
                throw std::runtime_error("DPI conversion changed the point size or shared font");

            // The editor paints glyphs with native GDI into these buffers.
            // Check the rendered pixels as well as the selected font metrics.
            buffered.SetBackground(*wxWHITE_BRUSH);
            buffered.Clear();
            HDC hdc = (HDC)buffered.GetHDC();
            ::SetTextColor(hdc, RGB(0, 0, 0));
            ::SetBkMode(hdc, TRANSPARENT);
            if (!::ExtTextOutW(hdc, 8, 8, 0, nullptr, L"HgMW", 4, nullptr))
                throw std::runtime_error("Cannot draw the font sample");
            buffered.SelectObject(wxNullBitmap);
            const wxImage pixels = bitmap.ConvertToImage();
            if (!pixels.IsOk())
                throw std::runtime_error("Cannot inspect rendered pixels");
            int firstInk = pixels.GetHeight(), lastInk = -1;
            for (int y = 0; y < pixels.GetHeight(); ++y)
                for (int x = 0; x < pixels.GetWidth(); ++x)
                    if (pixels.GetRed(x, y) < 128 && pixels.GetGreen(x, y) < 128 && pixels.GetBlue(x, y) < 128)
                    {
                        if (y < firstInk) firstInk = y;
                        if (y > lastInk) lastInk = y;
                    }
            const int inkHeight = lastInk - firstInk + 1;
            if (inkHeight <= 0)
                throw std::runtime_error("The drawing buffer contains no text");
            if (i == 0)
                baseInkHeight[style] = inkHeight;
            const int expectedInk = ::MulDiv(baseInkHeight[style], dpis[i], 96);
            if (inkHeight < expectedInk - 3 || inkHeight > expectedInk + 3)
                throw std::runtime_error("Rendered glyphs do not scale with DPI");

            std::cout << "DPI " << dpis[i] << ", style " << style
                      << ": selected font height " << -selected.lfHeight
                      << ", text height " << bufferedExtent.y
                      << ", rendered glyph height " << inkHeight << '\n';
        }
    }
}

int main(int argc, char** argv)
{
    if (!wxEntryStart(argc, argv))
        return 1;
    wxTheApp->SetExitOnFrameDelete(false);
    int result = 0;
    try
    {
        if (!wxTheApp->CallOnInit())
            throw std::runtime_error("Cannot initialize wxWidgets");
        CheckFonts();
        wxTheApp->OnExit();
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        result = 1;
    }
    wxEntryCleanup();
    return result;
}
