;;; init.el --- Initial file -*- lexical-binding: t; -*-

;;; Commentary:

;; Doom modules. After any change to this file: doom sync

;;; Code:

(doom! :input

       :completion
       (corfu +orderless +icons)   ; autocompletion in the buffer
       (vertico +icons)            ; minibuffer: searching for files, commands, ripgrep

       :ui
       doom
       dashboard
       hl-todo                     ; highlighting for TODO/FIXME/NOTE
       indent-guides
       modeline
       ophints
       (popup +defaults)
       (vc-gutter +pretty)         ; Git changes in the margins
       vi-tilde-fringe
       workspaces                  ; SPC TAB — project-based workspaces
       treemacs                    ; file tree: SPC o p

       :editor
       (evil +everywhere)          ; Vim key layout
       file-templates
       fold
       format                      ; SPC c f; without +onsave, to avoid reformatting someone else's code in the monolith
       multiple-cursors
       snippets

       :emacs
       (dired +icons)
       electric
       (ibuffer +icons)
       undo
       vc

       :term
       vterm                       ; full-fledged terminal: SPC o t

       :checkers
       syntax                      ; on-the-fly diagnostics with clangd / clippy

       :tools
       docker                      ; Dockerfile + container management
       (eval +overlay)
       lookup                      ; gd / gD — definition / references
       (lsp +eglot)                ; eglot instead of lsp-mode: lighter on large projects
       magit
       make
       tree-sitter

       :os
       tty

       :lang
       (cc +lsp +tree-sitter)      ; C/C++ + CMake (cmake-mode is included in the module)
       (rust +lsp +tree-sitter)
       emacs-lisp
       json
       yaml
       (markdown +grip)
       sh
       (org +pretty)

       :config
       (default +bindings +smartparens))

(provide 'init)
;;; init.el ends here
