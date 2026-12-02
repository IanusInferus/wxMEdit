///////////////////////////////////////////////////////////////////////////////
// Description: Font scaling for buffered editor drawing
// License:     GPLv3
///////////////////////////////////////////////////////////////////////////////
#ifndef _WXM_DPI_H_
#define _WXM_DPI_H_

#include <wx/bitmap.h>
#include <wx/display.h>
#include <wx/window.h>

namespace wxm
{
inline void SetBitmapDPI(wxBitmap& bitmap, const wxWindow& window)
{
#if defined(__WXMSW__) && wxCHECK_VERSION(3, 1, 3)
    // wxMSW memory DCs use the bitmap's scale factor to select font sizes.
    // The bitmap dimensions and editor coordinates remain physical pixels.
    bitmap.SetScaleFactor(double(window.GetDPI().y) / wxDisplay::GetStdPPI().y);
#endif
}
} // namespace wxm

#endif // _WXM_DPI_H_
