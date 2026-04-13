/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

import { CrLitElement } from '//resources/lit/v3_0/lit.rollup.js'
// @ts-expect-error
import { leoShowAlert } from '//resources/brave/leo.bundle.js'
import { loadTimeData } from '//resources/js/load_time_data.js'

import {
  BraveAccountBrowserProxy,
  BraveAccountBrowserProxyImpl,
} from './brave_account_browser_proxy.js'
import { BraveAccountStrings } from './brave_components_webui_strings.js'
import { getErrorMessage, showError } from './brave_account_common.js'
import { getHtml } from './brave_account_otp_dialog.html.js'
import {
  RegisterError,
  ResendConfirmationEmailError,
} from './brave_account.mojom-webui.js'

export class BraveAccountOtpDialogElement extends CrLitElement {
  static get is() {
    return 'brave-account-otp-dialog'
  }

  override render() {
    return getHtml.bind(this)()
  }

  static override get properties() {
    return {
      code: { type: String },
      isCodeValid: { type: Boolean },
    }
  }

  protected async onConfirmCodeButtonClicked() {
    try {
      await this.browserProxy.authentication.registerVerify(this.code)
    } catch (error) {
      let details: RegisterError

      if (error && typeof error === 'object') {
        details = error as RegisterError
      } else {
        console.error('Unexpected error:', error)
        details = { netErrorOrHttpStatus: null, errorCode: null }
      }

      showError({ kind: 'register', details })
    }
  }

  protected async onResendEmailCodeButtonClicked() {
    if (this.isResendingConfirmationEmail) return
    this.isResendingConfirmationEmail = true

    let error: ResendConfirmationEmailError | undefined

    try {
      await this.browserProxy.authentication.resendConfirmationEmail()
    } catch (e) {
      if (e && typeof e === 'object') {
        error = e as ResendConfirmationEmailError
      } else {
        console.error('Unexpected error:', e)
        error = { netErrorOrHttpStatus: null, errorCode: null }
      }
    }

    leoShowAlert(
      {
        type: error ? 'error' : 'success',
        title: loadTimeData.getString(
          error
            ? BraveAccountStrings.BRAVE_ACCOUNT_RESEND_CONFIRMATION_EMAIL_ERROR_TITLE
            : BraveAccountStrings.BRAVE_ACCOUNT_RESEND_CONFIRMATION_EMAIL_SUCCESS_TITLE,
        ),
        content: error
          ? getErrorMessage({ kind: 'resendConfirmationEmail', details: error })
          : loadTimeData.getString(
              BraveAccountStrings.BRAVE_ACCOUNT_RESEND_CONFIRMATION_EMAIL_SUCCESS,
            ),
      },
      30000,
    )

    this.isResendingConfirmationEmail = false
  }

  private browserProxy: BraveAccountBrowserProxy =
    BraveAccountBrowserProxyImpl.getInstance()
  private isResendingConfirmationEmail = false

  protected accessor code = ''
  protected accessor isCodeValid = false
}

declare global {
  interface HTMLElementTagNameMap {
    'brave-account-otp-dialog': BraveAccountOtpDialogElement
  }
}

customElements.define(
  BraveAccountOtpDialogElement.is,
  BraveAccountOtpDialogElement,
)
