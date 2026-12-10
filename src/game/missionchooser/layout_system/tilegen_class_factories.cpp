//============ Copyright (c) Valve Corporation, All rights reserved. ============
//
// Boilerplate code to generically register tilegen classes
// so they can be instantiated and parsed by name.
//
//===============================================================================

#include "tilegen_class_interfaces.h"
#include "tilegen_expressions.h"
#include "tilegen_actions.h"
#include "tilegen_ranges.h"
#include "tilegen_class_factories.h"

class CExit;
class CRoomTemplate;
class CRoomCandidate;

//-----------------------------------------------------------------------------
// Provide storage for the static expression class registries
// (one for each return type).
//-----------------------------------------------------------------------------
#define DEFINE_TILEGEN_EXPRESSION_FACTORY( ExpressionType ) \
	template<> \
	CUtlVector< ITilegenClassFactory< ITilegenExpression< ExpressionType > > * > CTilegenClassRegistry< ITilegenExpression< ExpressionType > >::m_FactoryList; \
	template<> \
	const char *CTilegenClassRegistry< ITilegenExpression< ExpressionType > >::m_pFactoryName = "Expression Registry (" #ExpressionType ")"

DEFINE_TILEGEN_EXPRESSION_FACTORY( bool );
DEFINE_TILEGEN_EXPRESSION_FACTORY( int );
DEFINE_TILEGEN_EXPRESSION_FACTORY( float );
DEFINE_TILEGEN_EXPRESSION_FACTORY( const char * );
DEFINE_TILEGEN_EXPRESSION_FACTORY( const CExit * );
DEFINE_TILEGEN_EXPRESSION_FACTORY( const CRoomTemplate * );
DEFINE_TILEGEN_EXPRESSION_FACTORY( const CRoom * );
DEFINE_TILEGEN_EXPRESSION_FACTORY( const CRoomCandidate * );
DEFINE_TILEGEN_EXPRESSION_FACTORY( ITilegenRange< const CExit * > * );
DEFINE_TILEGEN_EXPRESSION_FACTORY( const CTilegenState * );

//-----------------------------------------------------------------------------
// Provide storage for the static action class registry.
//-----------------------------------------------------------------------------
template<>
CUtlVector< ITilegenClassFactory< ITilegenAction > * > CTilegenClassRegistry< ITilegenAction >::m_FactoryList;
template<>
const char *CTilegenClassRegistry< ITilegenAction >::m_pFactoryName = "Action Registry";

//-----------------------------------------------------------------------------
// Provide storage for the static range class registries
// (one for each return type).
//-----------------------------------------------------------------------------
#define DEFINE_TILEGEN_RANGE_FACTORY( ExpressionType ) \
	template<> \
	CUtlVector< ITilegenClassFactory< ITilegenRange< ExpressionType > > * > CTilegenClassRegistry< ITilegenRange< ExpressionType > >::m_FactoryList; \
	template<> \
	const char *CTilegenClassRegistry< ITilegenRange< ExpressionType > >::m_pFactoryName = "Range Registry (" #ExpressionType ")"

DEFINE_TILEGEN_RANGE_FACTORY( const CExit * );

//-----------------------------------------------------------------------------
// Macros to implement virtual functions and create & register static instances
// of each class factory for expressions, actions, and ranges.
//-----------------------------------------------------------------------------
#define IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( ClassName, OperatorString ) \
	const char *CTilegenClassFactory< ITilegenExpression< ClassName::TExpressionValue >, ClassName >::GetName() { return OperatorString; } \
	const char *ClassName::GetTypeName() { return #ClassName; } \
	static CTilegenClassFactory< ITilegenExpression< ClassName::TExpressionValue >, ClassName > s_##ClassName##_Factory;

#define IMPLEMENT_TILEGEN_EXPRESSION( ClassName ) IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( ClassName, #ClassName )

#define REGISTER_TILEGEN_EXPRESSION( ClassName ) \
	CTilegenClassRegistry< ITilegenExpression< ClassName::TExpressionValue > >::AddFactory( &s_##ClassName##_Factory );

#define IMPLEMENT_TILEGEN_ACTION( ClassName ) \
	const char *CTilegenClassFactory< ITilegenAction, ClassName >::GetName() { return #ClassName; } \
	const char *ClassName::GetTypeName() { return #ClassName; } \
	static CTilegenClassFactory< ITilegenAction, ClassName > s_##ClassName##_Factory;

#define REGISTER_TILEGEN_ACTION( ClassName ) \
	CTilegenClassRegistry< ITilegenAction >::AddFactory( &s_##ClassName##_Factory );

#define IMPLEMENT_TILEGEN_RANGE( ClassName ) \
	const char *CTilegenClassFactory< ITilegenRange< ClassName::TElementValue >, ClassName >::GetName() { return #ClassName; } \
	static CTilegenClassFactory< ITilegenRange< ClassName::TElementValue >, ClassName > s_##ClassName##_Factory;

#define REGISTER_TILEGEN_RANGE( ClassName ) \
	CTilegenClassRegistry< ITilegenRange< ClassName::TElementValue > >::AddFactory( &s_##ClassName##_Factory );

//-----------------------------------------------------------------------------
// Every new expression, action, and range must be both implemented
// and registered here.
//-----------------------------------------------------------------------------

// rogue: in retrospect i should've just put template<> into the macro itself... too late..
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_Add, "+" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_Subtract, "-" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_FloatMultiply, "fmul" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_And, "&&" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_Or, "||" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_Not, "!" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_BoolToInt );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_IntToBool );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_FloatToInt );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_IntToFloat );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_Greater, ">" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_GreaterOrEqual, ">=" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_Equal, "==" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_NotEqual, "!=" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_Less, "<" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_LessOrEqual, "<=" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_LiteralInt );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_LiteralBool );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_LiteralFloat );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_LiteralString );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_StringEqual, "streq" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_StringNotEqual, "!streq" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_StringConcatenate, "concat" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_RoomName );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_RoomArea );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_ExtractRoomName );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_ExtractThemeName );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_LastPlacedRoom );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_SourceRoomFromExit );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_SourceRoomTemplateFromExit );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_ChokepointGrowSource );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_RoomChildCount );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_RoomTemplateFromName );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_XPosition );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_YPosition );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_HasTag );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_CanPlaceRandomly );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_NumTimesPlaced );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_ExitTag );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_ExitDirection );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_ParentState );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_StateName );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_MapReduceExits );
template<>
IMPLEMENT_TILEGEN_EXPRESSION( CTilegenExpression_CountExits );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_VariableInt, "var_int" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_VariableString, "var_string" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_VariableExit, "var_exit" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_VariableRoomCandidate, "var_room_candidate" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_VariableRoomTemplate, "var_room_template" );
template<>
IMPLEMENT_TILEGEN_EXPRESSION_OVERRIDE_NAME( CTilegenExpression_VariableState, "var_state" );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_NestedActions );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_SetVariableInt );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_SetVariableString );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_SetVariableBoolExpression );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_SetVariableAction );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_AddRoomCandidates );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_AddRoomCandidatesAtLocation );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_ChooseCandidate );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_FilterCandidatesByDirection );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_FilterCandidatesForLinearGrowth );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_SwitchState );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_FinishGeneration );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_EpicFail );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_EnsureRoomExists );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_AddConnectorRoomCandidates );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_PlaceComponent );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_AddInstances );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_AddInstanceToRoom );
template<>
IMPLEMENT_TILEGEN_ACTION( CTilegenAction_LoadLayout );
template<>
IMPLEMENT_TILEGEN_RANGE( CTilegenRange_NewOpenExits );
template<>
IMPLEMENT_TILEGEN_RANGE( CTilegenRange_ClosedExits );

void RegisterAllTilegenClasses()
{
	static bool bRegistered = false;

	if ( !bRegistered )
	{
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_Add );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_Subtract );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_FloatMultiply );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_And );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_Or );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_Not );

		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_BoolToInt );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_IntToBool );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_FloatToInt );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_IntToFloat );
		
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_Greater );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_GreaterOrEqual );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_Equal );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_NotEqual );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_Less );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_LessOrEqual );
		
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_LiteralInt );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_LiteralBool );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_LiteralFloat );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_LiteralString );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_StringEqual );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_StringNotEqual );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_StringConcatenate );

		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_RoomName );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_RoomArea );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_ExtractRoomName );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_ExtractThemeName );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_LastPlacedRoom );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_SourceRoomFromExit );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_SourceRoomTemplateFromExit );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_ChokepointGrowSource );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_RoomChildCount );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_RoomTemplateFromName );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_XPosition );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_YPosition );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_HasTag );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_CanPlaceRandomly );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_NumTimesPlaced );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_ExitTag );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_ExitDirection );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_ParentState );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_StateName );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_MapReduceExits );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_CountExits );

		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_VariableInt );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_VariableString );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_VariableExit );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_VariableRoomCandidate );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_VariableRoomTemplate );
		REGISTER_TILEGEN_EXPRESSION( CTilegenExpression_VariableState );

		REGISTER_TILEGEN_ACTION( CTilegenAction_NestedActions );
		REGISTER_TILEGEN_ACTION( CTilegenAction_SetVariableInt );
		REGISTER_TILEGEN_ACTION( CTilegenAction_SetVariableString );
		REGISTER_TILEGEN_ACTION( CTilegenAction_SetVariableBoolExpression );
		REGISTER_TILEGEN_ACTION( CTilegenAction_SetVariableAction );
		REGISTER_TILEGEN_ACTION( CTilegenAction_AddRoomCandidates );
		REGISTER_TILEGEN_ACTION( CTilegenAction_AddRoomCandidatesAtLocation );
		REGISTER_TILEGEN_ACTION( CTilegenAction_ChooseCandidate );
		REGISTER_TILEGEN_ACTION( CTilegenAction_FilterCandidatesByDirection );
		REGISTER_TILEGEN_ACTION( CTilegenAction_FilterCandidatesForLinearGrowth );
		REGISTER_TILEGEN_ACTION( CTilegenAction_SwitchState );
		REGISTER_TILEGEN_ACTION( CTilegenAction_FinishGeneration );
		REGISTER_TILEGEN_ACTION( CTilegenAction_EpicFail );
		REGISTER_TILEGEN_ACTION( CTilegenAction_EnsureRoomExists );
		REGISTER_TILEGEN_ACTION( CTilegenAction_AddConnectorRoomCandidates );
		REGISTER_TILEGEN_ACTION( CTilegenAction_PlaceComponent );
		REGISTER_TILEGEN_ACTION( CTilegenAction_AddInstances );
		REGISTER_TILEGEN_ACTION( CTilegenAction_AddInstanceToRoom );
		REGISTER_TILEGEN_ACTION( CTilegenAction_LoadLayout );

		REGISTER_TILEGEN_RANGE( CTilegenRange_NewOpenExits );
		REGISTER_TILEGEN_RANGE( CTilegenRange_ClosedExits );

		bRegistered = true;
	}
}

bool CreateActionAndCondition( KeyValues *pKeyValues, ITilegenAction **ppAction, ITilegenExpression< bool > **ppCondition )
{
	*ppCondition = NULL;
	*ppAction = CreateFromKeyValues< ITilegenAction >( pKeyValues );
	if ( *ppAction == NULL )
		return false;

	KeyValues *pConditionKey = pKeyValues->FindKey( "condition" );
	if ( pConditionKey != NULL )
	{
		*ppCondition = CreateFromKeyValues< ITilegenExpression< bool > >( pConditionKey );
		if ( *ppCondition == NULL )
			return false;
	}
	return true;
}

bool CreateActionAndConditionFromKeyValuesBlock( KeyValues *pParentKV, const char *pKeyName, const char *pParentClassName, ITilegenAction **ppAction, ITilegenExpression< bool > **ppCondition )
{
	*ppAction = NULL;
	*ppCondition = NULL;
	KeyValues *pSubKey = pParentKV->FindKey( pKeyName );
	if ( pSubKey == NULL )
	{
		Log_Warning( LOG_TilegenLayoutSystem, "Could not load sub-key '%s' for parent class '%s'.\n", pKeyName, pParentClassName );
		return false;
	}
	return CreateActionAndCondition( pSubKey, ppAction, ppCondition );
}
