import React from "react";

// A fixed 24 by 24 viewBox lets the same drawing scale to any icon size.
// currentColor inherits the surrounding CSS text colour.
// Each entry groups the SVG shapes for one named icon.
// Extra props pass through to the SVG so callers can apply their own styles.
export const I = ({ name, size = 20, ...props }) => {
  const paths = {
    plane: (
      <>
        <path d="M17 21v-8l5-3V8l-5 1-5-7-2 1 2 7-6 1-3-3-2 1 3 5-1 5 2 1 3-4 6-1 1 6Z" />
      </>
    ),
    swap: (
      <>
        <path d="M4 8h16m-4-4 4 4-4 4M20 16H4m4-4-4 4 4 4" />
      </>
    ),
    search: (
      <>
        <circle cx="10.5" cy="10.5" r="6.5" />
        <path d="m16 16 4 4" />
      </>
    ),
    route: (
      <>
        <circle cx="5" cy="18" r="2" />
        <circle cx="19" cy="5" r="2" />
        <path d="M7 18h7a4 4 0 0 0 0-8H9a4 4 0 0 1 0-8h6" />
      </>
    ),
    clock: (
      <>
        <circle cx="12" cy="12" r="9" />
        <path d="M12 7v5l3 2" />
      </>
    ),
    chevron: <path d="m6 9 6 6 6-6" />,
    arrow: <path d="M4 12h16m-6-6 6 6-6 6" />,
    ticket: (
      <>
        <path d="M3 7h18v4a2 2 0 0 0 0 4v3H3v-3a2 2 0 0 0 0-4z" />
        <path d="M15 7v3m0 2v3m0 2v1" />
      </>
    ),
    calendar: (
      <>
        <rect x="3" y="5" width="18" height="16" rx="2" />
        <path d="M7 3v4m10-4v4M3 10h18" />
      </>
    ),
    users: (
      <>
        <circle cx="9" cy="8" r="3" />
        <path d="M2 20v-2a6 6 0 0 1 12 0v2m3-15a3 3 0 0 1 0 6m1 3a5 5 0 0 1 4 5" />
      </>
    ),
    map: (
      <>
        <path d="m3 6 6-3 6 3 6-3v15l-6 3-6-3-6 3zm6-3v15m6-12v15" />
      </>
    ),
    menu: <path d="M3 6h18M3 12h18M3 18h18" />,
    x: <path d="m6 6 12 12M18 6 6 18" />,
    check: <path d="m5 12 5 5L20 7" />,
    pin: (
      <>
        <path d="M20 10c0 5-8 11-8 11S4 15 4 10a8 8 0 1 1 16 0Z" />
        <circle cx="12" cy="10" r="2.5" />
      </>
    ),
    info: (
      <>
        <circle cx="12" cy="12" r="9" />
        <path d="M12 11v5m0-9v1" />
      </>
    ),
    globe: (
      <>
        <circle cx="12" cy="12" r="9" />
        <path d="M3 12h18M12 3a16 16 0 0 1 0 18m0-18a16 16 0 0 0 0 18" />
      </>
    ),
    trash: (
      <>
        <path d="M4 6h16m-14 0 1 15h10l1-15M9 6V3h6v3m-4 4v7m4-7v7" />
      </>
    ),
    download: (
      <>
        <path d="M12 3v12m-5-5 5 5 5-5M4 17v4h16v-4" />
      </>
    ),
  };
  return (
    <svg
      width={size}
      height={size}
      viewBox="0 0 24 24"
      fill="none"
      stroke="currentColor"
      strokeWidth="1.65"
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      {...props}
    >
      {/* Use the info symbol if the requested name is missing. */}
      {paths[name] || paths.info}
    </svg>
  );
};
