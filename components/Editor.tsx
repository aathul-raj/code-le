'use client';
import { useEffect, useRef } from 'react';
import { EditorState, Compartment } from '@codemirror/state';
import {
  EditorView,
  keymap,
  lineNumbers,
  highlightActiveLine,
  highlightActiveLineGutter,
  drawSelection,
  highlightSpecialChars,
  rectangularSelection,
} from '@codemirror/view';
import { defaultKeymap, history, historyKeymap, indentWithTab } from '@codemirror/commands';
import { bracketMatching, indentOnInput, indentUnit, syntaxHighlighting, HighlightStyle } from '@codemirror/language';
import { cpp } from '@codemirror/lang-cpp';
import { lintGutter, setDiagnostics, type Diagnostic as CMDiagnostic } from '@codemirror/lint';
import { tags as t } from '@lezer/highlight';
import { vim, Vim, getCM } from '@replit/codemirror-vim';
import type { Diagnostic } from '@/lib/runner/types';

export type VimMode = 'normal' | 'insert' | 'visual' | 'replace' | null;

interface Props {
  initial: string;
  vimMode: boolean;
  readOnly?: boolean;
  diagnostics?: Diagnostic[];
  onChange?: (src: string) => void;
  onRun?: () => void;
  onSubmit?: () => void;
  onSave?: () => void;
  onActivity?: () => void;
  onVimMode?: (m: VimMode) => void;
  /** Bump to replace the document (e.g. reset to starter). */
  docKey?: string | number;
}

const theme = EditorView.theme(
  {
    '&': { backgroundColor: 'var(--bg)', color: 'var(--fg)', fontSize: 'var(--fs)' },
    '.cm-scroller': { fontFamily: 'var(--font)', lineHeight: 'var(--lh)' },
    '.cm-content': { caretColor: 'var(--accent)', padding: '0.5lh 0' },
    '.cm-cursor, .cm-dropCursor': { borderLeft: '1ch solid var(--accent)', marginLeft: '0' },
    '&.cm-focused': { outline: 'none' },
    '.cm-gutters': { backgroundColor: 'var(--bg)', color: 'var(--dim)', border: 'none', paddingRight: '1ch' },
    '.cm-activeLineGutter': { backgroundColor: 'transparent', color: 'var(--accent)' },
    '.cm-activeLine': { backgroundColor: 'var(--bg-alt)' },
    '&.cm-focused .cm-selectionBackground, .cm-selectionBackground, ::selection': {
      backgroundColor: 'var(--bg-sel) !important',
    },
    '.cm-matchingBracket': { backgroundColor: 'var(--bg-sel)', color: 'var(--fg-bright)', outline: 'none' },
    '.cm-fat-cursor': { background: 'var(--accent) !important', color: 'var(--bg) !important' },
    '&:not(.cm-focused) .cm-fat-cursor': { background: 'none !important', outline: '1px solid var(--accent)' },
    '.cm-panels': { backgroundColor: 'var(--bg-sel)', color: 'var(--fg-bright)' },
    '.cm-panels input': { fontFamily: 'var(--font)', color: 'var(--fg-bright)', background: 'transparent', border: 'none', outline: 'none' },
    '.cm-lintRange-error': { backgroundImage: 'none', textDecoration: 'underline wavy var(--fail)' },
    '.cm-lintRange-warning': { backgroundImage: 'none', textDecoration: 'underline wavy var(--warn)' },
    '.cm-tooltip': { backgroundColor: 'var(--bg)', border: '1px solid var(--fg)', color: 'var(--fg)' },
    '.cm-diagnostic': { fontFamily: 'var(--font)', borderLeft: '3px solid var(--fail)' },
    '.cm-diagnostic-warning': { borderLeftColor: 'var(--warn)' },
    '.cm-gutter-lint': { width: '1.2ch' },
    '.cm-lint-marker': { width: '0.8ch', height: '0.8ch' },
  },
  { dark: true },
);

// Restrained colours: structure through weight, a few hues for literals.
const highlight = HighlightStyle.define([
  { tag: [t.keyword, t.controlKeyword, t.operatorKeyword, t.modifier], color: 'var(--fg-bright)', fontWeight: '700' },
  { tag: [t.typeName, t.standard(t.typeName)], color: 'var(--fg-bright)' },
  { tag: [t.string, t.character, t.special(t.string)], color: 'var(--string)' },
  { tag: [t.number, t.bool, t.null], color: 'var(--number)' },
  { tag: [t.comment, t.lineComment, t.blockComment], color: 'var(--dim)' },
  { tag: [t.processingInstruction, t.meta], color: 'var(--pre)' },
  { tag: t.macroName, color: 'var(--pre)' },
  { tag: t.function(t.variableName), color: 'var(--fg-bright)' },
  { tag: t.invalid, color: 'var(--fail)' },
]);

// Vim ex commands are global; route them to whichever editor is mounted.
const exHandlers: { run?: () => void; submit?: () => void } = {};
let exDefined = false;
function defineEx() {
  if (exDefined) return;
  exDefined = true;
  Vim.defineEx('write', 'w', () => exHandlers.submit?.());
  Vim.defineEx('make', 'mak', () => exHandlers.run?.());
  Vim.defineEx('run', 'r', () => exHandlers.run?.());
}

export function Editor(props: Props) {
  const host = useRef<HTMLDivElement>(null);
  const view = useRef<EditorView | null>(null);
  const vimC = useRef(new Compartment());
  const roC = useRef(new Compartment());
  const cb = useRef(props);
  cb.current = props;

  useEffect(() => {
    defineEx();
    const run = () => (cb.current.onRun?.(), true);
    const submit = () => (cb.current.onSubmit?.(), true);
    const save = () => (cb.current.onSave?.(), true);
    const state = EditorState.create({
      doc: props.initial,
      extensions: [
        vimC.current.of(props.vimMode ? vim({ status: false }) : []),
        lineNumbers(),
        highlightActiveLineGutter(),
        highlightSpecialChars(),
        history(),
        drawSelection(),
        rectangularSelection(),
        indentOnInput(),
        indentUnit.of('    '),
        EditorState.tabSize.of(4),
        bracketMatching(),
        highlightActiveLine(),
        syntaxHighlighting(highlight),
        cpp(),
        lintGutter(),
        theme,
        roC.current.of(EditorState.readOnly.of(!!props.readOnly)),
        keymap.of([
          { key: 'Mod-Enter', run, preventDefault: true },
          { key: 'Mod-Shift-Enter', run: submit, preventDefault: true },
          { key: 'Mod-s', run: save, preventDefault: true },
          ...defaultKeymap,
          ...historyKeymap,
          indentWithTab,
        ]),
        EditorView.updateListener.of((u) => {
          if (u.docChanged) cb.current.onChange?.(u.state.doc.toString());
        }),
        EditorView.domEventHandlers({
          keydown: () => {
            cb.current.onActivity?.();
            return false;
          },
          mousedown: () => {
            cb.current.onActivity?.();
            return false;
          },
        }),
        EditorView.contentAttributes.of({ 'aria-label': 'C source editor', spellcheck: 'false', autocorrect: 'off' }),
      ],
    });
    const v = new EditorView({ state, parent: host.current! });
    view.current = v;
    return () => {
      v.destroy();
      view.current = null;
    };
    // The editor is created once; prop changes are applied through compartments below.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  useEffect(() => {
    exHandlers.run = () => cb.current.onRun?.();
    exHandlers.submit = () => cb.current.onSubmit?.();
  });

  useEffect(() => {
    const v = view.current;
    if (!v) return;
    v.dispatch({ effects: vimC.current.reconfigure(props.vimMode ? vim({ status: false }) : []) });
    if (!props.vimMode) {
      cb.current.onVimMode?.(null);
      return;
    }
    cb.current.onVimMode?.('normal');
    const cm = getCM(v);
    const onMode = (e: { mode: string }) => cb.current.onVimMode?.(e.mode as VimMode);
    cm?.on('vim-mode-change', onMode);
    return () => cm?.off('vim-mode-change', onMode);
  }, [props.vimMode]);

  useEffect(() => {
    view.current?.dispatch({ effects: roC.current.reconfigure(EditorState.readOnly.of(!!props.readOnly)) });
  }, [props.readOnly]);

  useEffect(() => {
    const v = view.current;
    if (!v || props.docKey === undefined) return;
    if (v.state.doc.toString() !== props.initial)
      v.dispatch({ changes: { from: 0, to: v.state.doc.length, insert: props.initial } });
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [props.docKey]);

  useEffect(() => {
    const v = view.current;
    if (!v) return;
    const doc = v.state.doc;
    const ds: CMDiagnostic[] = (props.diagnostics ?? [])
      .filter((d) => d.file === 'solution.c' && d.line >= 1 && d.line <= doc.lines)
      .map((d) => {
        const line = doc.line(d.line);
        const from = Math.min(line.from + Math.max(0, (d.col ?? 1) - 1), line.to);
        return { from, to: Math.max(from + 1, line.to), severity: d.severity, message: d.message };
      })
      .map((d) => ({ ...d, to: Math.min(d.to, doc.length) }));
    v.dispatch(setDiagnostics(v.state, ds));
  }, [props.diagnostics]);

  return <div ref={host} className="editor-wrap" onClick={() => view.current?.focus()} />;
}
