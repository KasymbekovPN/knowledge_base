;;; undo.el --- Keybindings for undo -*- lexical-binding: t; -*-

;;; Commentary:

;; Undo methods

;;; Code:

(defun kapani/undo ()
  "Undo. Works in nornal, visual, insert."
  (interactive)
  (when (evil-visual-state-p) (evil-exit-visual-state))
  (cond ((fboundp 'undo-fu-only-undo) (undo-fu-only-undo)) ;; :emacs undo (default)
        ((fboundp 'undo-tree-undo) (undo-tree-undo))       ;; :emacs (undo +tree)
        (t (undo))))

;;; undo.el ends here

