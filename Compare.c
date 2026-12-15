#include <string.h>
#include <ctype.h>
#include "DataTypes.h"
#include "Utilities.h"
#include "Tokenizer.h"
#include "Examine.h"
#include "Compare.h"
//-------------------------------------------------------------------------------------------------
int SameTerm(TERM Term1,TERM Term2,int AllowVariableRenaming,int AllowCommutation,
VARIABLERENAMING * RenamedVariables);
int DoSameFormula(FORMULA Formula1,FORMULA Formula2,int AllowVariableRenaming,
int AllowCommutation,VARIABLERENAMING * RenamedVariables);
//-------------------------------------------------------------------------------------------------
int SameVariables(VARIABLENODE Variable1,VARIABLENODE Variable2,int AllowVariableRenaming,
VARIABLERENAMING * RenamedVariables) {

    VARIABLERENAMING RenamingNode;
    int SameVariableModuloRenaming;

    if (AllowVariableRenaming) {
//----Search through the renaming nodes for the orginal
        RenamingNode = *RenamedVariables;
        while (RenamingNode != NULL && RenamingNode->OriginalVariable != Variable1) {
            RenamingNode = RenamingNode->NextVariableRenaming;
        }
//----No renaming node yet, so make one
        if (RenamingNode == NULL) {
            RenamingNode = (VARIABLERENAMING)
Malloc(sizeof(VariableRenamingNode));
            RenamingNode->OriginalVariable = Variable1;
            RenamingNode->RenamedVariable = Variable2;
            RenamingNode->NextVariableRenaming = *RenamedVariables;
            *RenamedVariables = RenamingNode;
            return(1);
        } else {
            return(RenamingNode->RenamedVariable == Variable2);
        }
    } else {
//----Otherwise they must point to the same node in the signature
        SameVariableModuloRenaming = Variable1->VariableName == Variable2->VariableName;
    }

    return(SameVariableModuloRenaming && SameTerm(Variable1->Instantiation,Variable2->Instantiation,
AllowVariableRenaming,0,RenamedVariables));
}
//-------------------------------------------------------------------------------------------------
int SameArguments(TERM Arguments1[],TERM Arguments2[],int Arity,int AllowVariableRenaming,
VARIABLERENAMING * RenamedVariables) {

    int Index;

//----For THF arguments don't exist despite arity
    if (Arguments1 == NULL || Arguments2 == NULL) {
        return(Arguments1 == Arguments2);
    } else {
        for (Index = 0; Index < Arity; Index++) {
            if (!SameTerm(Arguments1[Index],Arguments2[Index],AllowVariableRenaming,0,
RenamedVariables)) {
                return(0);
            }
        }
        return(1);
    }
}
//-------------------------------------------------------------------------------------------------
int SameTerm(TERM Term1,TERM Term2,int AllowVariableRenaming,int AllowCommutation,
VARIABLERENAMING * RenamedVariables) {

    TERM TermSwapper;
    int SameModuloCommutation;
    static String ErrorMessage;

    if (Term1 == NULL || Term2 == NULL) {
        return(Term1 == Term2);
    }

//DEBUG printf("Comparing terms with symbols %s and %s\n",GetSymbol(Term1),GetSymbol(Term2));
    if (Term1->Type != Term2->Type || Term1->FlexibleArity != Term2->FlexibleArity) {
//DEBUG printf("Types %s and %s or different flex %d and %d\n",TermTypeToString(Term1->Type),TermTypeToString(Term2->Type),Term1->FlexibleArity,Term2->FlexibleArity);
        return(0);
    }

    switch (Term1->Type) {
        case formula:
            return(DoSameFormula(Term1->TheSymbol.Formula,Term2->TheSymbol.Formula,
AllowVariableRenaming,AllowCommutation,RenamedVariables));
            break;
        case atom_as_term:
//DEBUG printf("The symbols are %s and %s\n",GetSymbol(Term1),GetSymbol(Term2));
//----If equality then compare modulo allowing commutation, else fall through to term case.
            if (Term1->TheSymbol.NonVariable == Term2->TheSymbol.NonVariable &&
!strcmp(GetSymbol(Term1),"=")) {
                if (SameArguments(Term1->Arguments,Term2->Arguments,
Term1->TheSymbol.NonVariable->Arity,AllowVariableRenaming,RenamedVariables)) {
                    return(1);
                } else if (AllowCommutation) {
                    TermSwapper = Term1->Arguments[0];
                    Term1->Arguments[0] = Term1->Arguments[1];
                    Term1->Arguments[1] = TermSwapper;
                    SameModuloCommutation = SameArguments(Term1->Arguments,
Term2->Arguments,Term1->TheSymbol.NonVariable->Arity,AllowVariableRenaming,RenamedVariables);
                    TermSwapper = Term1->Arguments[0];
                    Term1->Arguments[0] = Term1->Arguments[1];
                    Term1->Arguments[1] = TermSwapper;
                    return(SameModuloCommutation);
                } else {
                    return(0);
                }
            }
//----If not equality, treat as function.
        __attribute__((fallthrough));
        case a_type:
        case function:
//DEBUG printf("Compare %s type for %s and %s\n",TermTypeToString(Term1->Type),GetSymbol(Term1),GetSymbol(Term2));
            return(
//----Checking the symbols' nodes automatically checks the arity
Term1->TheSymbol.NonVariable == Term2->TheSymbol.NonVariable &&
SameArguments(Term1->Arguments,Term2->Arguments,Term1->TheSymbol.NonVariable->Arity,
AllowVariableRenaming,RenamedVariables));
            break;
        case variable:
//DEBUG printf("Compare variables %s and %s\n",GetSymbol(Term1),GetSymbol(Term2));fflush(stdout);
            return(SameVariables(Term1->TheSymbol.Variable,Term2->TheSymbol.Variable,
AllowVariableRenaming,RenamedVariables));
            break;
        default:
            snprintf(ErrorMessage,sizeof(ErrorMessage),"ERROR: %s is not a term type for comparison",
TermTypeToString(Term1->Type));
            CodingError(ErrorMessage);
            return(0);
            break;
    }
}
//-------------------------------------------------------------------------------------------------
int SameQuantifiedFormula(QuantifiedFormulaType Formula1,QuantifiedFormulaType 
Formula2,int AllowVariableRenaming,int AllowCommutation,VARIABLERENAMING * RenamedVariables) {

    return(Formula1.Quantifier == Formula2.Quantifier &&
Formula1.ExistentialCount == Formula2.ExistentialCount &&
SameTerm(Formula1.Variable,Formula2.Variable,AllowVariableRenaming,0,RenamedVariables) &&
DoSameFormula(Formula1.VariableType,Formula2.VariableType,AllowVariableRenaming,AllowCommutation,
RenamedVariables) &&
DoSameFormula(Formula1.Formula,Formula2.Formula,AllowVariableRenaming,AllowCommutation,
RenamedVariables));
}
//-------------------------------------------------------------------------------------------------
int SameBinaryFormula(BinaryFormulaType Formula1,BinaryFormulaType Formula2,
int AllowVariableRenaming,int AllowCommutation,VARIABLERENAMING * RenamedVariables) {

    return(Formula1.Connective == Formula2.Connective &&
DoSameFormula(Formula1.LHS,Formula2.LHS,AllowVariableRenaming,AllowCommutation,RenamedVariables) &&
DoSameFormula(Formula1.RHS,Formula2.RHS,AllowVariableRenaming,AllowCommutation,RenamedVariables));
}
//-------------------------------------------------------------------------------------------------
int SameUnaryFormula(UnaryFormulaType Formula1,UnaryFormulaType Formula2,
int AllowVariableRenaming,int AllowCommutation,VARIABLERENAMING * RenamedVariables) {

    return(Formula1.Connective == Formula2.Connective &&
DoSameFormula(Formula1.Formula,Formula2.Formula,AllowVariableRenaming,
AllowCommutation,RenamedVariables));
}
//-------------------------------------------------------------------------------------------------
int DoSameFormula(FORMULA Formula1,FORMULA Formula2,int AllowVariableRenaming,
int AllowCommutation,VARIABLERENAMING * RenamedVariables) {

    static String ErrorMessage;
    int Result;

    if (Formula1 == NULL || Formula2 == NULL) {
        return(Formula1 == Formula2);
    }

    if (Formula1->Type != Formula2->Type) {
//DEBUG printf("Formula Type SHIT\n");
        return(0);
    }

    switch (Formula1->Type) {
        case quantified:
            Result = SameQuantifiedFormula(Formula1->FormulaUnion.QuantifiedFormula,
Formula2->FormulaUnion.QuantifiedFormula,AllowVariableRenaming,AllowCommutation,RenamedVariables);
//DEBUG printf("Result from comparing these two quantified is %d:\n",Result);
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula1,0,1,none,0);
//DEBUG printf("\n");
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula2,0,1,none,0);
//DEBUG printf("\n");
            break;
        case binary:
            Result = SameBinaryFormula(Formula1->FormulaUnion.BinaryFormula,
Formula2->FormulaUnion.BinaryFormula,AllowVariableRenaming,AllowCommutation,RenamedVariables);
//DEBUG printf("Result from comparing these two binary is %d:\n",Result);
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula1,0,1,none,0);
//DEBUG printf("\n");
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula2,0,1,none,0);
//DEBUG printf("\n");
            break;
        case unary:
            Result = SameUnaryFormula(Formula1->FormulaUnion.UnaryFormula,
Formula2->FormulaUnion.UnaryFormula,AllowVariableRenaming,AllowCommutation,RenamedVariables);
//DEBUG printf("Result from comparing these two unary is %d:\n",Result);
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula1,0,1,none,0);
//DEBUG printf("\n");
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula2,0,1,none,0);
//DEBUG printf("\n");
            break;
        case atom:
        case applied_connective:
            Result = SameTerm(Formula1->FormulaUnion.Atom,Formula2->FormulaUnion.Atom,
AllowVariableRenaming,AllowCommutation,RenamedVariables);
//DEBUG printf("Result from comparing these two atom is %d:\n",Result);
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula1,0,1,none,0);
//DEBUG printf("\n");
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula2,0,1,none,0);
//DEBUG printf("\n");
            break;
        default:
            snprintf(ErrorMessage,sizeof(ErrorMessage),"ERROR: %s is not a formula type for comparison",
FormulaTypeToString(Formula1->Type));
            CodingError(ErrorMessage);
            Result = 0;
            break;
    }
    return(Result);
}
//-------------------------------------------------------------------------------------------------
int SameFormula(FORMULA Formula1,FORMULA Formula2,int AllowVariableRenaming,int AllowCommutation) {

    VARIABLERENAMING RenamedVariables;
    VARIABLERENAMING NextNode;
    int Result;

    RenamedVariables = NULL;
//DEBUG printf("Compare these two:\n");
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula1,0,1,none,0);
//DEBUG printf("\n");
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula2,0,1,none,0);
//DEBUG printf("\n");
    Result = DoSameFormula(Formula1,Formula2,AllowVariableRenaming,AllowCommutation,
&RenamedVariables);
//DEBUG printf("Result from comparing these two is %d:\n",Result);
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula1,0,1,none,0);
//DEBUG printf("\n");
//DEBUG PrintTSTPFormula(stdout,tptp_fof,Formula2,0,1,none,0);
//DEBUG printf("\n");

//----Free renamed variable list
    while (RenamedVariables != NULL) {
        NextNode = RenamedVariables->NextVariableRenaming;
        Free((void **)&RenamedVariables);
        RenamedVariables = NextNode;
    }

    return(Result);
}
//-------------------------------------------------------------------------------------------------
int SameFormulaInAnnotatedFormulae(ANNOTATEDFORMULA AnnotatedFormula1,
ANNOTATEDFORMULA AnnotatedFormula2,int AllowVariableRenaming,int AllowCommutation) {

//DEBUG printf("Compare in SameFormulaInAnnotatedFormulae\n");fflush(stdout);
//DEBUG PrintAnnotatedTSTPNode(stdout,AnnotatedFormula1,tptp,1);fflush(stdout);
//DEBUG printf("with\n");fflush(stdout);
//DEBUG PrintAnnotatedTSTPNode(stdout,AnnotatedFormula2,tptp,1);fflush(stdout);
    if (LogicalAnnotatedFormula(AnnotatedFormula1)) {
        return(CheckAnnotatedFormula(AnnotatedFormula2,AnnotatedFormula1->Syntax) &&
SameFormula(AnnotatedFormula1->AnnotatedFormulaUnion.AnnotatedTSTPFormula.FormulaWithVariables->
Formula,AnnotatedFormula2->AnnotatedFormulaUnion.AnnotatedTSTPFormula.FormulaWithVariables->
Formula,AllowVariableRenaming,AllowCommutation));
    } else {
        return(0);
    }
}
//-------------------------------------------------------------------------------------------------
int SameAnnotatedFormula(ANNOTATEDFORMULA AnnotatedFormula1,ANNOTATEDFORMULA AnnotatedFormula2,
int CheckName,int CheckRole,int AllowVariableRenaming,int AllowCommutation) {

//DEBUG printf("Compare in SameAnnotatedFormula\n");fflush(stdout);
//DEBUG PrintAnnotatedTSTPNode(stdout,AnnotatedFormula1,tptp,1);fflush(stdout);
//DEBUG printf("with\n");fflush(stdout);
//DEBUG PrintAnnotatedTSTPNode(stdout,AnnotatedFormula2,tptp,1);fflush(stdout);
    return(
(!CheckName || !strcmp(GetName(AnnotatedFormula1,NULL),GetName(AnnotatedFormula2,NULL))) &&
(!CheckRole || GetRole(AnnotatedFormula1,NULL) == GetRole(AnnotatedFormula2,NULL)) &&
SameFormulaInAnnotatedFormulae(AnnotatedFormula1,AnnotatedFormula2,AllowVariableRenaming,
AllowCommutation)); 
}
//-------------------------------------------------------------------------------------------------
//int SameFormulaInAnnotatedFormulaString(ANNOTATEDFORMULA AnnotatedFormula,
//char * AnnotatedFormulaString,int AllowVariableRenaming) {
//
//    LISTNODE Head2;
//    SIGNATURE Signature;
//    int Same;
//
//----Need to pass in the Signature because test uses signature nodes AAAARGH
//    if ((Head2 = ParseStringOfFormulae(AnnotatedFormulaString,Signature,0,
//NULL)) != NULL) {
//        Same = SameFormulaInAnnotatedFormulae(AnnotatedFormula,
//Head2->AnnotatedFormula,AllowVariableRenaming);
//        FreeListOfAnnotatedFormulae(&Head2);
//    } else {
//        return(0);
//    }
//}
//-------------------------------------------------------------------------------------------------
