;;; key.el --- Keybindings -*- lexical-binding: t; -*-

;;; Commentary:

;; Keybindings.

;;; Code:

(load! "kapani/edit/copy.el")
(load! "kapani/edit/cut.el")
(load! "kapani/edit/paste.el")
(load! "kapani/edit/select.el")
(load! "kapani/edit/undo.el")
(load! "kapani/edit/redo.el")
(load! "kapani/indent/indent.el")
(load! "kapani/org/org.el")

(use-package! reverse-im
  :config
  (setq reverse-im-input-methods '("russian-computer"))
  (reverse-im-mode t))

(map! :nvi "C-S-c"              #'kapani/copy
      :nvi "C-S-d"              #'kapani/cut
      :nvi "C-S-v"              #'kapani/paste
      :nvi "C-S-a"              #'kapani/select-all
      :nvi "C-/"                #'evilnc-comment-or-uncomment-lines
      :nvi "C-z"                #'kapani/undo
      :nvi "C-S-z"              #'kapani/redo
      :nvi "S-<left>"           (kapani/shift-select #'left-char)
      :nvi "S-<right>"          (kapani/shift-select #'right-char)
      :nvi "S-<up>"             (kapani/shift-select #'previous-line)
      :nvi "S-<down>"           (kapani/shift-select #'next-line)
      :nvi "C-S-<left>"         (kapani/shift-select #'backward-word)
      :nvi "C-S-<right>"        (kapani/shift-select #'forward-word)
      :nvi "C-f"                #'consult-line
      :nvi "C-s"                #'save-buffer
      :nvi "C-S-s"              #'write-file
      :nv  "<tab>"              #'kapani/indent-right
      :nv  "<backtab>"          #'kapani/indent-left
      :i   "<backtab>"          #'evil-shift-left-line)

(map! :after org
      :map org-mode-map
      :nvi "M-<up>"             #'org-metaup
      :nvi "M-<down>"           #'org-metadown
      :nvi "M-<left>"           #'org-metaleft
      :nvi "M-<right>"          #'org-metaright
      :nvi "M-S-<left>"         #'org-shiftmetaleft
      :nvi "M-S-<right>"        #'org-shiftmetaright)

(map! :after org
      :map org-mode-map
      :localleader ; SPC-m
      :desc "Toggle pretty" "p" #'kapani/org-toggle-pretty)

(provide 'key)
;;; key.el ends here
