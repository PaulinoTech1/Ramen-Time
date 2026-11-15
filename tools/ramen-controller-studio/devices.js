/* Device presets for the RAMEN CONTROLLER STUDIO device emulator.
 *
 * APPROXIMATION, NOT OS EMULATION: viewport sizes and safe-area insets
 * below are approximate CSS-pixel values for layout checking only. They
 * are not measured on any device, not read from any OS, and must never be
 * presented as validated device behavior. The Studio's job is to show
 * whether a layout stays inside the safe area at a given aspect ratio and
 * inset shape; the controller page reads the live env(safe-area-inset-*)
 * values at render time on the real phone.
 *
 * Insets are given for the device's natural (portrait) orientation:
 * {top, right, bottom, left} in CSS px. The Studio rotates them for
 * landscape display. Notch shapes: 'none', 'punch-hole' (centered camera
 * cutout on the top edge in portrait), 'dynamic-island' (centered pill),
 * 'notch' (centered wide cutout). Browser chrome heights are the
 * simulated address-bar / toolbar heights the Studio draws when the
 * chrome simulation toggle is on; real browsers vary.
 */
var STUDIO_DEVICES = [
  {
    id: 'pixel-10-pro-xl',
    name: 'Pixel 10 Pro XL (target)',
    viewport: { w: 412, h: 915 },
    insets: { top: 24, right: 0, bottom: 0, left: 0 },
    notch: 'punch-hole',
    notchSize: { w: 14, h: 14 },
    chrome: { top: 56, bottom: 0 },
    note: 'Target host phone. Punch-hole camera, portrait top edge.'
  },
  {
    id: 'pixel-8',
    name: 'Pixel 8 (generic Android)',
    viewport: { w: 412, h: 915 },
    insets: { top: 24, right: 0, bottom: 0, left: 0 },
    notch: 'punch-hole',
    notchSize: { w: 14, h: 14 },
    chrome: { top: 56, bottom: 0 },
    note: 'Generic modern Android phone, same class as the target.'
  },
  {
    id: 'small-android',
    name: 'Small Android (360px)',
    viewport: { w: 360, h: 740 },
    insets: { top: 24, right: 0, bottom: 0, left: 0 },
    notch: 'punch-hole',
    notchSize: { w: 12, h: 12 },
    chrome: { top: 56, bottom: 0 },
    note: 'Narrow phone: checks layouts do not assume a wide viewport.'
  },
  {
    id: 'iphone-16',
    name: 'iPhone 16 (Dynamic Island)',
    viewport: { w: 393, h: 852 },
    insets: { top: 59, right: 0, bottom: 34, left: 0 },
    notch: 'dynamic-island',
    notchSize: { w: 120, h: 34 },
    chrome: { top: 56, bottom: 0 },
    note: 'Dynamic Island + home-indicator bottom inset (approximate).'
  },
  {
    id: 'iphone-se',
    name: 'iPhone SE (no notch)',
    viewport: { w: 375, h: 667 },
    insets: { top: 0, right: 0, bottom: 0, left: 0 },
    notch: 'none',
    notchSize: { w: 0, h: 0 },
    chrome: { top: 56, bottom: 44 },
    note: 'Small screen, no cutout: checks small-viewport fit.'
  },
  {
    id: 'tablet-10',
    name: 'Tablet 10 inch (landscape-first)',
    viewport: { w: 800, h: 1280 },
    insets: { top: 0, right: 0, bottom: 0, left: 0 },
    notch: 'none',
    notchSize: { w: 0, h: 0 },
    chrome: { top: 56, bottom: 0 },
    note: 'Large viewport: checks layouts scale up without crowding.'
  },
  {
    id: 'custom',
    name: 'Custom dimensions',
    viewport: { w: 412, h: 915 },
    insets: { top: 0, right: 0, bottom: 0, left: 0 },
    notch: 'none',
    notchSize: { w: 0, h: 0 },
    chrome: { top: 0, bottom: 0 },
    note: 'User-entered width, height, and insets (Studio fields).'
  }
];

if (typeof module !== 'undefined' && module.exports) module.exports = STUDIO_DEVICES;
