// Copyright © Unbroken AB
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

namespace NMib::NLog
{
#if DMibSysLogSeverities
	CSysLogCatScope::CSysLogCatScope(CSystemLogger &_SysLog, DMibKeepsArgument char const *_pCategory) noexcept
		: m_SysLog(_SysLog)
		, m_pCategory(_pCategory)
	{
		if (*m_pCategory)
			m_SysLog.f_PushCategoryScope(*this);
	}

	CSysLogCatScope::~CSysLogCatScope()
	{
		if (*m_pCategory)
			m_SysLog.f_PopCategoryScope(*this);
	}

	CSysLogOpScope::CSysLogOpScope(CSystemLogger &_SysLog, DMibKeepsArgument char const *_pOperation) noexcept
		: m_SysLog(_SysLog)
		, m_pOperation(_pOperation)
	{
		if (*m_pOperation)
			m_SysLog.f_PushOperationScope(*this);
	}

	CSysLogOpScope::~CSysLogOpScope()
	{
		if (*m_pOperation)
			m_SysLog.f_PopOperationScope(*this);
	}

	// The formatters of logged values must not throw, as string formatting itself doesn't. A formatter that throws ends the process here.
	template <typename tf_CMessage, typename ...tfp_CArgs>
	inline_always void fg_SysLog(CLogLocationTag _Loc, ESeverity _Sev, tf_CMessage &&_Msg, tfp_CArgs && ...p_Args) noexcept
	{
		NMib::fg_GetSys()->f_GetLogger().f_Log(_Loc, _Sev, NStr::fg_Format<CLogStr>(fg_Forward<tf_CMessage>(_Msg), fg_Forward<tfp_CArgs>(p_Args)...));
	}
#endif
}
