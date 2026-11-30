export function Keys() {
  return (
    <dl className="kv">
      <dt>
        <kbd>Ctrl</kbd>-<kbd>Enter</kbd>
      </dt>
      <dd>run visible tests</dd>
      <dt>
        <kbd>Ctrl</kbd>-<kbd>Shift</kbd>-<kbd>Enter</kbd>
      </dt>
      <dd>submit (all tests)</dd>
      <dt>
        <kbd>:make</kbd> / <kbd>:w</kbd>
      </dt>
      <dd>run / submit, in vim mode</dd>
      <dt>
        <kbd>Ctrl</kbd>-<kbd>s</kbd>
      </dt>
      <dd>save draft (drafts also autosave)</dd>
      <dt>
        <kbd>?</kbd>
      </dt>
      <dd>toggle this help</dd>
      <dt>
        <span className="dim">Cmd works for Ctrl on macOS</span>
      </dt>
      <dd />
    </dl>
  );
}
