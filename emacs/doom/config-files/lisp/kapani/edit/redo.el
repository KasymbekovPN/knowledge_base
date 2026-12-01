;;; redo.el --- Keybindings for redo -*- lexical-binding: t; -*-

;;; Commentary:

;; Redo methods.

;;; Code:

;; (defun kapani/redo ()
;;   "Return canceled."
;;   (interactive)
;;   (when (evil-visual-state-p) (evil-exit-visual-state))
;;   (cond ((fboundp 'undo-fu-only-redo) (undo-fu-only-redo))
;;         ((fboundp 'undo-tree-redo) (undo-tree-redo))
;;         (t (undo-redo))))

(defun kapani/redo ()
  "Redo the last undone change."
  (interactive)
  (when (evil-visual-state-p) (evil-exit-visual-state))
  (cond ((fboundp 'undo-tree-redo) (undo-tree-redo))
        (t (undo-redo))))

;;; redo.el ends here

