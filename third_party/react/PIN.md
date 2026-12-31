React 19.2.8 and react-dom 19.2.8 (https://react.dev), MIT, see LICENSE. One file for the pages of the card editor, which have no build step and ask no other site
for code: it sets `React` and `ReactDOM` ({ createRoot, flushSync }).

Made with esbuild 0.28.2 from

    import * as React from "react";
    import { createRoot } from "react-dom/client";
    import { flushSync } from "react-dom";
    globalThis.React = React; globalThis.ReactDOM = { createRoot, flushSync };

    esbuild entry.js --bundle --minify --format=iife --define:process.env.NODE_ENV='"production"' --legal-comments=inline --outfile=react.js
