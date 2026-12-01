;;; select.el --- Function for selection -*- lexical-binding: t; -*-

;;; Commentary:

;; Select factions

;;; Code:

(defun kapani/select-all ()
  "Select all."
  (interactive)
  (if (evil-insert-state-p)
      (mark-whole-buffer)
    (evil-visual-select (point-min) (point-max) 'line)))

(defun kapani/shift-select (cmd)
  "Return a command that run CMD with shift-selection enabled."
  (lambda ()
    (interactive)
    (setq this-command-keys-shift-translated t)
    (call-interactively cmd)))

;;; select.el ends here

