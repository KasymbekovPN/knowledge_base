;;; indent.el -*- lexical-binding: t; -*-

;;; indent.el --- Indent functions -*- lexical-binding: t; -*-

;;; Commentary:

;; Indent functions.

;;; Code:

(defun kapani/indent-right ()
  "Shift the selection or the current line right, keep the selection."
  (interactive)
  (if (evil-visual-state-p)
      (progn
        (call-interactively #'evil-shift-right)
        (evil-normal-state)
        (evil-visual-restore))
    (evil-shift-left (line-beginning-position) (line-end-position))))
;; (defun kapani/indent-right ()
;;   "Shift the selection or the current line right, keeping the selection."
;;   (interactive)
;;   (if (evil-visual-state-p)
;;       (progn
;;         (call-interactively #'evil-shift-right)
;;         (evil-normal-state)
;;         (evil-visual-restore))
;;     (evil-shift-right (line-beginning-position) (line-end-position))))


(defun kapani/indent-left ()
  "Shift the selection or the current line left, keeping the selection."
  (interactive)
  (if (evil-visual-state-p)
      (progn
        (call-interactively #'evil-shift-left)
        (evil-normal-state)
        (evil-visual-restore))
    (evil-shift-left (line-beginning-position) (line-end-position))))

;;; indent.el ends here
